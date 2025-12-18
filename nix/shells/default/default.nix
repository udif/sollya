{
  mkShell,

  rlwrap,

  sprinkle,
}:

mkShell {
  name = "sollya.dev";

  packages = [ rlwrap ];

  inputsFrom = [ sprinkle.output.packages.default ];
}
