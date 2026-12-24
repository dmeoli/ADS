# Copyright Spack Project Developers. See COPYRIGHT file for details.
#
# SPDX-License-Identifier: (Apache-2.0 OR MIT)

from spack_repo.builtin.build_systems.cmake import CMakePackage

from spack.package import *


class Ads(CMakePackage):
    """The algorithms and data structures of Montresor's textbook,
    Algoritmi e Strutture Dati, as a header-only C++20 library."""

    homepage = "https://github.com/dmeoli/ADS"
    url = "https://github.com/dmeoli/ADS/releases/download/v0.1.0/ADS-0.1.0.tar.gz"
    git = "https://github.com/dmeoli/ADS.git"

    maintainers("dmeoli")

    license("BSL-1.0", checked_by="dmeoli")

    version("main", branch="main")
    version("0.1.0", sha256="3a95aa39198f4ef81d891cdee34e4310d6d9c0ea7e752e58a12a522c9ac43b87")

    depends_on("cxx", type="build")
    depends_on("cmake@3.21:", type="build")
    depends_on("highway")

    def cmake_args(self):
        return [
            self.define("ADS_BUILD_TESTS", self.run_tests),
            self.define("BUILD_TESTING", self.run_tests),
            self.define("ADS_WITH_GMP", False),
            self.define("ADS_WITH_BLAS", False),
            self.define("ADS_WITH_BOOST", False),
            self.define("ADS_WITH_HIGHWAY", True),
            self.define("ADS_WITH_LEMON", False),
            self.define("ADS_WITH_MPI", False),
            self.define("ADS_WITH_STDPAR", False),
            self.define("ADS_WITH_STDEXEC", False),
            self.define("ADS_WITH_TASKFLOW", False),
            self.define("ADS_WITH_KOKKOS", False),
            self.define("ADS_WITH_BOOST_MPI", False),
            self.define("ADS_WITH_HWLOC", False),
            self.define("ADS_WITH_CEREAL", False),
            self.define("ADS_WITH_EIGEN", False),
            self.define("ADS_WITH_METIS", False),
            self.define("ADS_WITH_KAHIP", False),
            self.define("ADS_WITH_GRAPHBLAS", False),
            self.define("ADS_WITH_NETWORKIT", False),
            self.define("ADS_WITH_CROARING", False),
            self.define("ADS_WITH_SDSL", False),
            self.define("ADS_WITH_PYTHON", False),
        ]
