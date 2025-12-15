{
  sprinkles ? null,
}:

let
  source = import ./lon.nix;

  input = source: {
    nixpkgs = import source.nixpkgs {
      config = {
        allowAliases = false;
        allowUnfree = true;
      };
    };

    sprinkles = if sprinkles == null then import source.sprinkles else sprinkles;
  };
in

(input source).sprinkles.new {
  inherit input source;

  output = self: {

    packages.default = self.input.nixpkgs.callPackage ./packages/default { sprinkle = self; };
    package = self.output.packages.default;

    shells.default = self.input.nixpkgs.callPackage ./shells/default { sprinkle = self; };
    shell = self.output.shells.default;

    root = ../.;
  };
}
