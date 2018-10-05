<a name="ge"></a> 
<div class="divName"> 
<h2 class="name">Name:</h2> <?php linkTo("command","ge",">=");?> 
<span class="smallDescription">greater-than-or-equal-to operator 
</span> 
</div> 
<div class="divUsage"> 
<h2 class="category">Usage: </h2> 
<span class="commandline"><span class="arg">expr1</span> <?php linkTo("command","ge",">=");?> <span class="arg">expr2</span> : (<span class="type">constant</span>, <span class="type">constant</span>) -> <span class="type">boolean</span></span> 
 
</div> 
<div class="divParameters"> 
<h2 class="category">Parameters: </h2> 
<ul> 
<li><span class="arg">expr1</span> and <span class="arg">expr2</span> represent constant expressions</li> 
</ul> 
</div> 
<div class="divDescription"> 
<h2 class="category">Description: </h2><ul> 
<li>The operator <?php linkTo("command","ge",">=");?> evaluates to true iff its operands <span class="arg">expr1</span> and 
<span class="arg">expr2</span> evaluate to two floating-point numbers a1 
respectively a2 with the global precision <?php linkTo("command","prec","prec");?> and 
a1 is greater than or equal to a2. The user should 
be aware of the fact that because of floating-point evaluation, the 
operator <?php linkTo("command","ge",">=");?> is not exactly the same as the mathematical 
operation "greater-than-or-equal-to". 
</ul> 
</div> 
<div class="divExamples"> 
<div class="divExample"> 
<h2 class="category">Example 1: </h2> 
&nbsp;&nbsp;&nbsp;&gt; 5 >= 4;<br> 
&nbsp;&nbsp;&nbsp;true<br> 
&nbsp;&nbsp;&nbsp;&gt; 5 >= 5;<br> 
&nbsp;&nbsp;&nbsp;true<br> 
&nbsp;&nbsp;&nbsp;&gt; 5 >= 6;<br> 
&nbsp;&nbsp;&nbsp;false<br> 
&nbsp;&nbsp;&nbsp;&gt; exp(2) >= exp(1);<br> 
&nbsp;&nbsp;&nbsp;true<br> 
&nbsp;&nbsp;&nbsp;&gt; log(1) >= exp(2);<br> 
&nbsp;&nbsp;&nbsp;false<br> 
</div> 
<div class="divExample"> 
<h2 class="category">Example 2: </h2> 
&nbsp;&nbsp;&nbsp;&gt; prec = 12;<br> 
&nbsp;&nbsp;&nbsp;The precision has been set to 12 bits.<br> 
&nbsp;&nbsp;&nbsp;&gt; 16384.1 >= 16385.1;<br> 
&nbsp;&nbsp;&nbsp;true<br> 
</div> 
</div> 
<div class="divSeeAlso"> 
<span class="category">See also: </span><?php linkTo("command","equal","==");?>, <?php linkTo("command","neq","!=");?>, <?php linkTo("command","gt",">");?>, <?php linkTo("command","le","<=");?>, <?php linkTo("command","lt","<");?>, <?php linkTo("command","in","in");?>, <?php linkTo("command","not","!");?>, <?php linkTo("command","and","&&");?>, <?php linkTo("command","or","||");?>, <?php linkTo("command","prec","prec");?> 
</div> 
