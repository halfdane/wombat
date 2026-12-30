{
  description = "Wombat - todo.txt app and Plasma widget for KDE";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachSystem [ "x86_64-linux" "aarch64-linux" ] (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
        kde = pkgs.kdePackages;
      in
      {
        devShells.default = pkgs.mkShell {
          nativeBuildInputs = [
            pkgs.cmake
            pkgs.ninja
            pkgs.pkg-config
            pkgs.clang-tools
            pkgs.clang
            pkgs.gdb
            pkgs.python3
            pkgs.go-task
            pkgs.openspec
            kde.extra-cmake-modules
            kde.wrapQtAppsHook
          ];
          buildInputs = [
            kde.qtbase
            kde.qtdeclarative
            kde.qttools
            kde.kcoreaddons
            kde.kconfig
            kde.ki18n
            kde.kio
            kde.kirigami
            kde.kirigami-addons
            kde.libplasma
            kde.plasma-workspace
          ];
          shellHook = ''
            echo "wombat dev shell"
            echo "  task configure | build | test | check | spec:validate"
          '';
        };

        formatter = pkgs.nixpkgs-fmt;
      });
}
