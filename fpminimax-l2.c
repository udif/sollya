
#include "expression.h"
#include "fplll_wrapper.h"
#include "general.h"
#include "infnorm.h"
#include <gmp.h>

#define coeff(i, j, n) (((i) - 1) * (n) + (j) - 1)
#define coeff0(i, j, n) ((i) * (n) + (j))

enum L2_RETURN_VALUES {
  CORRECT,
  SCALAR_PRODUCT_POLE_DETECTED,
};

int mpq_cmpabs(mpq_t a, mpq_t b) {
  mpq_t temp1, temp2;
  int res;

  mpq_init(temp1);
  mpq_init(temp2);

  mpq_abs(temp1, a);
  mpq_abs(temp2, b);
  res = mpq_cmp(temp1, temp2);

  mpq_clear(temp1);
  mpq_clear(temp2);

  return res;
}

void mpq_fma(mpq_t r, mpq_t a, mpq_t b, mpq_t c) {
  mpq_t temp;
  mpq_init(temp);

  mpq_mul(temp, a, b);
  mpq_add(r, temp, c);
  mpq_clear(temp);
  return;
}

/* n is the number of columns                */
/* p is the number of lines (p>=n)           */
/* the system is supposed to be invertible   */
/* returns 1 if the system is singular       */
int exact_system_solve(mpq_t *res, mpq_t *M, mpq_t *b, int p, int n) {
  chain *i_list = NULL;
  chain *j_list = NULL;
  chain *curri;
  chain *currj;
  int i0, j0, i, j, k;
  int *var;
  mpq_t max, lambda;
  int *order_i = (int *)safeCalloc(n, sizeof(int));
  int *order_j = (int *)safeCalloc(n, sizeof(int));

  mpq_init(max);
  mpq_init(lambda);

  for (i = 1; i <= p; i++) {
    var = (int *)safeMalloc(sizeof(int));
    *var = i;
    i_list = addElement(i_list, (void *)var);
  }
  for (j = 1; j <= n; j++) {
    var = (int *)safeMalloc(sizeof(int));
    *var = j;
    j_list = addElement(j_list, (void *)var);
  }

  // Triangulation by Gaussian elimination
  i0 = j0 = -1;
  for (k = 1; k <= n; k++) {
    mpq_set_ui(max, 0, 1);

    // In this part, we search for the biggest element of the matrix
    curri = i_list;
    while (curri != NULL) {
      currj = j_list;
      while (currj != NULL) {
        i = *(int *)(curri->value);
        j = *(int *)(currj->value);
        if (mpq_cmpabs(M[coeff(i, j, n)], max) >= 0) {
          i0 = i;
          j0 = j;
          mpq_set(max, M[coeff(i, j, n)]);
        }
        currj = currj->next;
      }
      curri = curri->next;
    }

    i_list = removeInt(i_list, i0);
    j_list = removeInt(j_list, j0);

    order_i[k - 1] = i0;
    order_j[k - 1] = j0;

    if (mpq_cmp_ui(M[coeff(i0, j0, n)], 0, 1) == 0) {
      printMessage(1, SOLLYA_MSG_FPMINIMAX_SINGULAR_MATRIX,
                   (const char *)"Error: fpminimax: singular matrix\n");
      freeChain(i_list, freeIntPtr);
      freeChain(j_list, freeIntPtr);
      mpq_clear(max);
      mpq_clear(lambda);
      safeFree(order_i);
      safeFree(order_j);
      return 1;
    }

    // Here we update the matrix and the second member
    curri = i_list;
    while (curri != NULL) {
      i = *(int *)(curri->value);
      mpq_div(lambda, M[coeff(i, j0, n)], M[coeff(i0, j0, n)]);
      mpq_neg(lambda, lambda);

      currj = j_list;
      while (currj != NULL) {
        j = *(int *)(currj->value);
        mpq_fma(M[coeff(i, j, n)], lambda, M[coeff(i0, j, n)],
                M[coeff(i, j, n)]);
        currj = currj->next;
      }

      mpq_fma(b[i - 1], lambda, b[i0 - 1], b[i - 1]);
      mpq_set_ui(M[coeff(i, j0, n)], 0,
                 1); // this line is not useful strictly speaking
      curri = curri->next;
    }
  }
  /*********************************************************************/

  freeChain(i_list, freeIntPtr);
  freeChain(j_list, freeIntPtr);

  // Resolution of the system itself
  i_list = NULL;
  for (i = 1; i <= n; i++) {
    var = (int *)safeMalloc(sizeof(int));
    *var = order_i[i - 1];
    i_list = addElement(i_list, (void *)var);
  }

  for (k = n; k >= 1; k--) {
    i0 = order_i[k - 1];
    j0 = order_j[k - 1];

    mpq_div(res[j0 - 1], b[i0 - 1], M[coeff(i0, j0, n)]);

    i_list = removeInt(i_list, i0);

    curri = i_list;
    while (curri != NULL) {
      i = *(int *)(curri->value);
      mpq_neg(M[coeff(i, j0, n)], M[coeff(i, j0, n)]);
      mpq_fma(b[i - 1], M[coeff(i, j0, n)], res[j0 - 1], b[i - 1]);
      curri = curri->next;
    }
  }

  safeFree(order_i);
  safeFree(order_j);
  freeChain(i_list, freeIntPtr);
  mpq_clear(max);
  mpq_clear(lambda);
  return 0;
}

/*
 * Compute the scalar product ∫ (fg) ÷ √(1 - x²) dx, modulo a rescaling from
 * (a, b) to (-1, 1)
 * */
int scalar_product(mpfr_t res, node *f, node *g, node *w, chain *nodes,
                   chain *f_at_nodes, chain *g_at_nodes, chain *w_at_nodes,
                   mpfr_t a, mpfr_t b) {

  mpfr_prec_t prec = getToolPrecision();

  enum L2_RETURN_VALUES status = CORRECT;

  mpfr_t tmp;
  mpfr_init2(tmp, prec);

  // pi_k will contain π ÷ 2k
  mpfr_t pi_k;
  mpfr_init2(pi_k, prec);
  mpfr_const_pi(pi_k, MPFR_RNDN);
  mpfr_div_2si(pi_k, pi_k, 1, MPFR_RNDN);

  // zero_mpfr is a double precision mpfr value that is equal to 0
  mpfr_t zero_mpfr;
  mpfr_init_set_d(zero_mpfr, 0.0, MPFR_RNDN);

  mpfr_t midpoint;
  mpfr_init2(midpoint, prec);
  mpfr_add(midpoint, a, b, MPFR_RNDN);
  mpfr_div_2si(midpoint, midpoint, 1, MPFR_RNDN);

  // Follow the advence in the chain for the functions and the nodes values
  chain *n_cur = nodes, *f_cur = f_at_nodes, *g_cur = g_at_nodes,
        *w_cur = w_at_nodes;

  // The actual value of the scalar product
  char stop = 0;
  size_t k = 1;

  mpfr_t value, n_value, eps, cutoff;
  mpfr_inits2(prec, value, n_value, eps, cutoff, NULL);

  // The cutoff to determine equality is 2^{-prec + 10} to allow some leeway in
  // computing the sums
  mpfr_set_si_2exp(cutoff, 1, -(prec - 10), MPFR_RNDN);

  // Combined is the tree representing f×g × w
  node *combined = makeMul(makeMul(copyTree(f), copyTree(g)), copyTree(w));

  // Compute the initial value: (c(a) + c(b)) / 2
  {
    int r;
    mpfr_t ca, cb;
    mpfr_inits2(prec, ca, cb, NULL);

    r = evaluateFaithfulWithCutOffFast(ca, combined, NULL, a, zero_mpfr, prec);

    if (r == 0 || r == 3) {
      status = SCALAR_PRODUCT_POLE_DETECTED;
      goto scalar_product_end;
    }

    r = evaluateFaithfulWithCutOffFast(cb, combined, NULL, b, zero_mpfr, prec);

    if (r == 0 || r == 3) {
      status = SCALAR_PRODUCT_POLE_DETECTED;
      goto scalar_product_end;
    }

    mpfr_add(value, ca, cb, MPFR_RNDN);
    mpfr_div_2si(value, value, 1, MPFR_RNDN);

    mpfr_clear(ca);
    mpfr_clear(cb);
  }

  // Ensure that the first value is computed, we might hev gotten an empty chain
  {
    if (!nodes->value) {
      nodes->value = safeMalloc(sizeof(mpfr_t));
      mpfr_t *tbl = nodes->value;

      mpfr_init2(tbl[0], prec);
      mpfr_set(tbl[0], midpoint, MPFR_RNDN);
    }

#define ENSURE_INITIAL_VALUE(x, fail)                                          \
  if (!x##_at_nodes->value) {                                                  \
    x##_at_nodes->value = safeMalloc(sizeof(mpfr_t));                          \
                                                                               \
    mpfr_t *tbl = x##_at_nodes->value;                                         \
    mpfr_init2(tbl[0], prec);                                                  \
                                                                               \
    int r = evaluateFaithfulWithCutOffFast(tbl[0], f, NULL, midpoint,          \
                                           zero_mpfr, prec);                   \
                                                                               \
    if (r == 0 || r == 3) {                                                    \
      if (fail) {                                                              \
        status = SCALAR_PRODUCT_POLE_DETECTED;                                 \
        goto scalar_product_end;                                               \
      } else {                                                                 \
        mpfr_set_nan(tbl[0]);                                                  \
      }                                                                        \
    }                                                                          \
  }

    ENSURE_INITIAL_VALUE(f, 1);
    ENSURE_INITIAL_VALUE(g, 1);
    ENSURE_INITIAL_VALUE(w, 0);
  }

  do {
    mpfr_t *f_val = f_cur->value, *g_val = g_cur->value, *w_val = w_cur->value;
    mpfr_t *r_nodes = n_cur->value;

    mpfr_set_d(n_value, 0.0, MPFR_RNDN);

    // Compute the sum over the current nodes
    for (size_t i = 0; i < k; i++) {
      // If no value could be computed for w, fall back on the evaluation of the
      // combined function
      if (mpfr_nan_p(w_val[i])) {
        int r = evaluateFaithfulWithCutOffFast(tmp, combined, NULL, r_nodes[i],
                                               zero_mpfr, prec);
        if (r == 0 || r == 3) {
          status = SCALAR_PRODUCT_POLE_DETECTED;
          goto scalar_product_end;
        }
      } else {
        mpfr_mul(tmp, f_val[i], g_val[i], MPFR_RNDN);
        mpfr_mul(tmp, tmp, w_val[i], MPFR_RNDN);
      }

      mpfr_add(n_value, n_value, tmp, MPFR_RNDN);
    }

    mpfr_div_ui(n_value, n_value, k, MPFR_RNDN);

    // Check if the two values are equal
    mpfr_div(eps, n_value, value, MPFR_RNDN);
    mpfr_sub_d(eps, eps, 0.5, MPFR_RNDN);

    if (mpfr_cmpabs(eps, cutoff) > 0) {
      stop = 1;

      // Scale the final result
      mpfr_sub(res, b, a, MPFR_RNDN);
      mpfr_div_2si(res, res, 1, MPFR_RNDN);
      mpfr_const_pi(tmp, MPFR_RNDN);
      mpfr_mul(res, res, tmp, MPFR_RNDN);
      mpfr_mul(res, res, value, MPFR_RNDN);

    } else {

      // Update the new value
      mpfr_div_2si(value, value, 1, MPFR_RNDN);
      mpfr_add(value, value, n_value, MPFR_RNDN);

      // Advance one step
      k = k << 1;

      // We might need to compute more values of the Chebyshev nodes, do it now
      if (!n_cur->next) {
        // Update pi_k as we doubled the value of k
        mpfr_div_2si(pi_k, pi_k, 1, MPFR_RNDN);

        // Fill out the Chebyshev nodes
        n_cur->next = safeMalloc(sizeof(chain));

        n_cur = n_cur->next;
        n_cur->value = safeMalloc(sizeof(mpfr_t) * k);

        mpfr_t *tbl = n_cur->value;

        for (size_t i = 0; i < k; i++) {
          mpfr_init2(tbl[i], prec);
          // Compute cos((2i + 1) π / 2k)
          mpfr_mul_ui(tbl[i], pi_k, 2 * i + 1, MPFR_RNDN);
          mpfr_cos(tbl[i], tbl[i], MPFR_RNDN);

          /*
           * x lives in (-1, 1) but we need values in (a, b), this is a simple
           * linear rescaling: x -> ((a + b) + (b - a) × x) ÷ 2
           */

          mpfr_sub(tmp, b, a, MPFR_RNDN);
          mpfr_mul(tmp, tmp, tbl[i], MPFR_RNDN);
          mpfr_div_ui(tmp, tmp, 2, MPFR_RNDN);

          mpfr_add(tbl[i], midpoint, tmp, MPFR_RNDN);
        }
      }

      // Ensure that the next values are available, for f and g, w is allowed to
      // have a pole on the interval, provided that the combined function
      // correctly evaluates

#define ENSURE_VALUES_AT_NODES(x, fail)                                        \
  if (!x##_cur->next) {                                                        \
    x##_cur->next = safeMalloc(sizeof(chain));                                 \
    x##_cur = x##_cur->next;                                                   \
    x##_cur->value = safeMalloc(sizeof(mpfr_t) * k);                           \
                                                                               \
    mpfr_t *tbl = x##_cur->value;                                              \
    mpfr_t *r_nodes = n_cur->value;                                            \
                                                                               \
    for (size_t i = 0; i < k; i++) {                                           \
      mpfr_init2(tbl[i], prec);                                                \
      int r = evaluateFaithfulWithCutOffFast(tbl[i], f, NULL, r_nodes[i],      \
                                             zero_mpfr, prec);                 \
                                                                               \
      if (r == 0 || r == 3) {                                                  \
        if (fail) {                                                            \
          status = SCALAR_PRODUCT_POLE_DETECTED;                               \
          goto scalar_product_end;                                             \
        } else {                                                               \
          mpfr_set_nan(tbl[i]);                                                \
        }                                                                      \
      }                                                                        \
    }                                                                          \
  }

      ENSURE_VALUES_AT_NODES(f, 1);
      ENSURE_VALUES_AT_NODES(g, 1);
      ENSURE_VALUES_AT_NODES(w, 0);
    }
  } while (!stop && (k < (1ul << 16)));

scalar_product_end:
  mpfr_clears(cutoff, eps, midpoint, n_value, pi_k, tmp, value, zero_mpfr,
              NULL);
  return status;
};

chain *FPminimaxL2Main(chain *f, chain *monomials, chain *formats, mpfr_t a,
                       mpfr_t b, node *w) {

  mpfr_prec_t prec = getToolPrecision();

  chain *res = NULL;

  mpfr_t tmp;
  mpfr_init2(tmp, prec);

  size_t dim = lengthChain(monomials);

  if (lengthChain(formats) < dim) {
    printMessage(1, SOLLYA_MSG_FPMINIMAX_NOT_ENOUGH_FORMATS,
                 (const char *)"Error: FPminimax: not enough formats!\n");
    return NULL;
  }

  if (lengthChain(f) < dim) {
    printMessage(
        1, SOLLYA_MSG_FPMINIMAX_NOT_ENOUGH_COEFFICIENTS,
        (const char *)"Error: FPminimaxL2: not enough coefficients!\n");
    return NULL;
  }

  // w2 := w²
  node *w2 = makePow(copyTree(w), makeConstantInt(2));

  // Initialize the chains for memoization
  chain nodes = {NULL, NULL}, w2_at_nodes = {NULL, NULL};

  chain *monomials_at_nodes = safeMalloc(sizeof(chain) * dim);

  for (size_t i = 0; i < dim; i++) {
    monomials_at_nodes[i].value = NULL;
    monomials_at_nodes[i].next = NULL;
  }

  // Compute the Gram matrix of the monomials
  pushTimeCounter();
  mpfr_t *Gram = safeMalloc(sizeof(mpfr_t) * dim * dim);

  for (size_t i = 0; i < dim * dim; i++) {
    mpfr_init2(Gram[i], prec);
  }

  for (size_t i = 0; i < dim; i++) {
    node *fi = accessInList(monomials, i);

    for (size_t j = 0; j <= i; j++) {
      node *fj = accessInList(monomials, j);

      // NOTE: Fail if we cannot compute the scalar product
      if (scalar_product(Gram[coeff0(i, j, dim)], fi, fj, w2, &nodes,
                         &monomials_at_nodes[i], &monomials_at_nodes[j],
                         &w2_at_nodes, a, b)) {
        goto fpminimaxl2_end;
      };

      mpfr_set(Gram[coeff0(j, i, dim)], Gram[coeff0(i, j, dim)], MPFR_RNDN);
    }
  }
  popTimeCounter("FPminimaxL2: Computing the Gram matrix of the basis.");

  // Perform the Gram-Schmidt orthogonalization
  mpfr_t *g_norms = safeMalloc(sizeof(mpfr_t) * dim);

  for (size_t i = 0; i < dim; i++) {
    mpfr_init2(g_norms[i], prec);
  }

  mpfr_t *B = safeMalloc(sizeof(mpfr_t) * (dim + 1) * (dim + 1));
  // mpfr_t *D = safeMalloc(sizeof(mpfr_t) * dim * dim);
  mpfr_t *D = Gram;

  for (size_t i = 0; i < (dim + 1) * (dim + 1); i++) {
    mpfr_init2(B[i], prec);
    mpfr_set_d(B[i], 0.0, MPFR_RNDN);
  }

  /* for (size_t i = 0; i < dim * dim; i++) {
    mpfr_init2(D[i], prec);
    mpfr_set(D[i], Gram[i], MPFR_RNDN);
  } */

  {
    mpfr_t x;
    mpfr_init2(x, prec);

    for (size_t i = 0; i < dim; i++) {
      for (size_t j = 0; j < i; j++) {
        mpfr_div(x, D[coeff0(i, j, dim)], D[coeff0(j, j, dim)], MPFR_RNDN);

        for (size_t l = 0; l < dim; l++) {
          // Update the norms of the vectors
          mpfr_mul(tmp, x, D[coeff0(l, j, dim)], MPFR_RNDN);
          mpfr_sub(D[coeff0(l, i, dim)], D[coeff0(l, i, dim)], tmp, MPFR_RNDN);

          // Update the transition matrix
          mpfr_mul(tmp, x, B[coeff0(i, l, dim)], MPFR_RNDN);
          mpfr_add(B[coeff0(j, l, dim + 1)], B[coeff0(j, l, dim + 1)], tmp,
                   MPFR_RNDN);
        }

        for (size_t l = 0; l < dim; l++) {
          // Update the norms of the vectors
          mpfr_mul(tmp, x, D[coeff0(j, l, dim)], MPFR_RNDN);
          mpfr_sub(D[coeff0(i, l, dim)], D[coeff0(i, l, dim)], tmp, MPFR_RNDN);
        }
      }

      mpfr_set(g_norms[i], D[coeff0(i, i, dim)], MPFR_RNDN);
    }

    // Set magic values in B so that LLL will do the Babai algorithm for free
    for (size_t i = 0; i < dim; i++) {
      mpfr_set(B[coeff0(dim, i, dim + 1)], *(mpfr_t *)accessInList(f, i),
               MPFR_RNDN);
    }

    mpfr_clear(x);
  }

  for (size_t i = 0; i < dim * dim; i++) {
    mpfr_clear(D[i]);
  }

  safeFree(D);

  // Do the correct rescaling to obtain an integer matrix
  mpfr_exp_t expo_min = mpfr_get_emax();

  {
    mpfr_t max;
    mpfr_init2(max, prec);
    mpfr_set_ui(max, 0, MPFR_RNDN);

#define update_expo_min(c)                                                     \
  if ((!mpfr_zero_p(c)) && (mpfr_get_exp(c) < expo_min)) {                     \
    expo_min = mpfr_get_exp(c);                                                \
  }

    for (size_t i = 0; i < dim; i++) {
      for (size_t j = 0; j < dim; j++) {
        mpfr_div_2si(B[coeff0(i, j, dim + 1)], B[coeff0(i, j, dim + 1)],
                     *(int *)accessInList(formats, j), MPFR_RNDN);

        // Update the maximum value
        if (mpfr_cmpabs(max, B[coeff0(i, j, dim + 1)]) < 0) {
          mpfr_abs(max, B[coeff0(i, j, dim + 1)], GMP_RNDN);
        }

        // Update the minimal exponent
        update_expo_min(B[coeff0(i, j, dim + 1)]);
      }

      // Also check the last column for the minimal exponent
      update_expo_min(B[coeff0(i, dim, dim + 1)]);
    }

    // Set a big value in the last column
    mpfr_mul_ui(B[coeff(dim, dim, dim + 1)], max, dim, MPFR_RNDN);

    update_expo_min(B[coeff0(dim, dim, dim + 1)]);

    mpfr_mul_2si(B[coeff0(dim, dim, dim + 1)], B[coeff0(dim, dim, dim + 1)],
                 prec - expo_min, MPFR_RNDN);

    mpfr_clear(max);
  }

  {
    // A is a matrix of rationals that will be used for fplll
    mpq_t *A = safeMalloc((dim + 1) * (dim + 1) * sizeof(mpq_t));

    for (size_t i = 0; i < (dim + 1) * (dim + 1); i++) {
      mpq_init(A[i]);
    }

    {
      mpq_t *reduced = safeMalloc(sizeof(mpq_t) * (dim + 1));

      for (size_t i = 0; i < dim + 1; i++) {
        mpq_init(reduced[i]);
      }

      {
        mpz_t z;
        mpz_init(z);

        for (size_t i = 0; i < dim; i++) {
          for (size_t j = 0; j < dim; j++) {
            mpfr_mul_2si(B[coeff0(i, j, dim + 1)], B[coeff0(i, j, dim + 1)],
                         prec - expo_min, MPFR_RNDN);

            // Casts B[i,j] into a mpz_t
            mpfr_get_z(z, B[coeff0(i, j, dim + 1)], MPFR_RNDN);

            // Casts mpzval into a mpq_t
            mpq_set_z(A[coeff0(i, j, dim + 1)], z);
          }
        }

        mpz_clear(z);
      }

      // LLL reduction
      pushTimeCounter();
      fplll_wrapper(reduced, A, dim, dim);
      popTimeCounter("FPminimaxL2: LLL call");

      // Getting the coefficients
      {
        mpq_t *coefficients = safeMalloc(sizeof(mpq_t) * (dim + 1));

        for (size_t i = 0; i < dim + 1; i++) {
          mpq_init(coefficients[i]);
        }

        pushTimeCounter();
        exact_system_solve(coefficients, A, reduced, dim + 1, dim + 1);
        popTimeCounter("FPminimaxL2: Solving the system to retrieve the final "
                       "coefficients");

        for (size_t i = dim; i > 0; i--) {
          mpfr_t *c = safeMalloc(sizeof(mpfr_t));
          mpfr_init2(*c, prec);
          mpfr_set_q(*c, coefficients[i - 1], MPFR_RNDN);

          res = addElement(res, c);

          mpq_clear(coefficients[i - 1]);
        }

        safeFree(coefficients);
      }

      for (size_t i = 0; i < dim + 1; i++) {
        mpq_clear(reduced[i]);
      }

      safeFree(reduced);
    }

    for (size_t i = 0; i < (dim + 1) * (dim + 1); i++) {
      mpq_clear(A[i]);
    }

    safeFree(A);
  }

fpminimaxl2_end:

  // Free the chains of values
#define FREE_CHAIN_VALUES(x)                                                   \
  for (size_t _i = 0; _i < lengthChain(x); _i++) {                             \
    mpfr_t *tbl = accessInList(x, _i);                                         \
                                                                               \
    for (size_t _j = 0; _j < (1ul << _i); _j++) {                              \
      mpfr_clear(tbl[_j]);                                                     \
    };                                                                         \
  }                                                                            \
                                                                               \
  freeChain(x, freeIntPtr);

  FREE_CHAIN_VALUES(&nodes);
  FREE_CHAIN_VALUES(&w2_at_nodes);

  for (size_t i = 0; i < dim; i++) {
    FREE_CHAIN_VALUES(&monomials_at_nodes[i]);
  }

  safeFree(monomials_at_nodes);

  freeNode(w2);

  mpfr_clears(tmp, NULL);

  return res;
}
