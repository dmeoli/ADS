# The derivation of ADS for nixpkgs, as pkgs/by-name/ad/ads/package.nix
{
  lib,
  stdenv,
  fetchurl,
  cmake,
  libhwy,
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "ads";
  version = "0.1.0";

  src = fetchurl {
    url = "https://github.com/dmeoli/ADS/releases/download/v${finalAttrs.version}/ADS-${finalAttrs.version}.tar.gz";
    hash = "sha256-OpWqORmPTvgdiRze405DENbZwOp+dS5YoSpSLJrEO4c=";
  };

  nativeBuildInputs = [ cmake ];
  propagatedBuildInputs = [
    libhwy
    libhwy.contrib
  ];

  cmakeFlags = [
    (lib.cmakeBool "ADS_BUILD_TESTS" finalAttrs.doCheck)
    (lib.cmakeFeature "ADS_WITH_GMP" "OFF")
    (lib.cmakeFeature "ADS_WITH_BLAS" "OFF")
    (lib.cmakeFeature "ADS_WITH_BOOST" "OFF")
    (lib.cmakeFeature "ADS_WITH_HIGHWAY" "ON")
    (lib.cmakeFeature "ADS_WITH_LEMON" "OFF")
    (lib.cmakeFeature "ADS_WITH_MPI" "OFF")
    (lib.cmakeFeature "ADS_WITH_STDPAR" "OFF")
    (lib.cmakeFeature "ADS_WITH_STDEXEC" "OFF")
    (lib.cmakeFeature "ADS_WITH_TASKFLOW" "OFF")
    (lib.cmakeFeature "ADS_WITH_KOKKOS" "OFF")
    (lib.cmakeFeature "ADS_WITH_BOOST_MPI" "OFF")
    (lib.cmakeFeature "ADS_WITH_HWLOC" "OFF")
    (lib.cmakeFeature "ADS_WITH_CEREAL" "OFF")
    (lib.cmakeFeature "ADS_WITH_EIGEN" "OFF")
    (lib.cmakeFeature "ADS_WITH_METIS" "OFF")
    (lib.cmakeFeature "ADS_WITH_KAHIP" "OFF")
    (lib.cmakeFeature "ADS_WITH_GRAPHBLAS" "OFF")
    (lib.cmakeFeature "ADS_WITH_NETWORKIT" "OFF")
    (lib.cmakeFeature "ADS_WITH_CROARING" "OFF")
    (lib.cmakeFeature "ADS_WITH_SDSL" "OFF")
    (lib.cmakeFeature "ADS_WITH_PYTHON" "OFF")
  ];

  doCheck = true;

  meta = {
    description = "Header-only C++20 algorithms and data structures";
    homepage = "https://github.com/dmeoli/ADS";
    changelog = "https://github.com/dmeoli/ADS/blob/v${finalAttrs.version}/CHANGELOG.md";
    license = lib.licenses.boost;
    maintainers = [ ];
    platforms = lib.platforms.all;
  };
})
