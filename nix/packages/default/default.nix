{
  lib,
  stdenv,

  autoreconfHook,
  bison,
  flex,

  gmp,
  mpfr,
  mpfi,
  libxml2,
  fplll,

  sprinkle,
}:

let
  inherit (lib) any getDev getExe';

  inherit (lib.fileset)
    gitTracked
    intersection
    fileFilter
    toSource
    unions
    ;

  inherit (sprinkle.output) root;
in

stdenv.mkDerivation {
  pname = "sollya";
  version = "8.0+git";

  src = toSource {
    inherit root;

    fileset = intersection (gitTracked root) (
      unions (
        [
          # Include all C files
          (fileFilter (
            file:
            any file.hasExt [
              "c"
              "cpp"
              "h"
              "l"
              "y"
            ]
          ) root)
        ]
        ++ (map (path: root + "/${path}") [
          "AUTHORS"
          "ChangeLog"
          "NEWS"
          "README"

          "doc"
          "m4"

          "tests-lib"
          "tests-tool"

          "Makefile.am"
          "configure.ac"

          "sollya.1"
          "sollya.map"
          "sollya.h2m"
        ])
      )
    );
  };

  nativeBuildInputs = [
    autoreconfHook
    bison
    flex
  ];

  buildInputs = [
    gmp
    mpfr
    mpfi
    libxml2
    fplll
  ];

  configureFlags = [
    "--with-xml2-config=${getExe' (getDev libxml2) "xml2-config"}"
  ];

  enableParallelBuilding = true;

  env = {
    YFLAGS = "-Wno-yacc";
  };

  doCheck = true;

  meta = with lib; {
    description = "Tool environment for safe floating-point code development";
    mainProgram = "sollya";
    homepage = "https://www.sollya.org/";
    license = licenses.cecill-c;
    platforms = platforms.unix;
  };
}
