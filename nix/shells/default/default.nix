{
  mkShell,

  sprinkle,
}:

mkShell {
  name = "sollya.dev";

  inputsFrom = [ sprinkle.output.packages.default ];
}
