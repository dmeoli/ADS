class Ads < Formula
  desc "Algorithms and data structures of Montresor's textbook, in C++20"
  homepage "https://github.com/dmeoli/ADS"
  url "https://github.com/dmeoli/ADS/releases/download/v0.1.0/ADS-0.1.0.tar.gz"
  sha256 "3a95aa39198f4ef81d891cdee34e4310d6d9c0ea7e752e58a12a522c9ac43b87"
  license "BSL-1.0"
  head "https://github.com/dmeoli/ADS.git", branch: "main"

  depends_on "cmake" => :build
  depends_on "highway"

  def install
    system "cmake", "-S", ".", "-B", "build", "-DADS_BUILD_TESTS=OFF",
           "-DADS_WITH_GMP=OFF", "-DADS_WITH_BLAS=OFF", "-DADS_WITH_BOOST=OFF",
           "-DADS_WITH_HIGHWAY=ON",
           "-DADS_WITH_LEMON=OFF",
           "-DADS_WITH_MPI=OFF", "-DADS_WITH_STDPAR=OFF",
           "-DADS_WITH_STDEXEC=OFF", "-DADS_WITH_TASKFLOW=OFF",
           "-DADS_WITH_KOKKOS=OFF", "-DADS_WITH_BOOST_MPI=OFF",
           "-DADS_WITH_HWLOC=OFF", "-DADS_WITH_CEREAL=OFF",
           "-DADS_WITH_EIGEN=OFF", "-DADS_WITH_METIS=OFF",
           "-DADS_WITH_KAHIP=OFF", "-DADS_WITH_GRAPHBLAS=OFF",
           "-DADS_WITH_NETWORKIT=OFF", "-DADS_WITH_CROARING=OFF",
           "-DADS_WITH_SDSL=OFF", "-DADS_WITH_PYTHON=OFF",
           *std_cmake_args
    system "cmake", "--install", "build"
  end

  test do
    (testpath/"CMakeLists.txt").write <<~CMAKE
      cmake_minimum_required(VERSION 3.21)
      project(use LANGUAGES CXX)
      find_package(ADS REQUIRED)
      add_executable(use use.cpp)
      target_link_libraries(use PRIVATE ADS::ADS)
    CMAKE
    (testpath/"use.cpp").write <<~CPP
      #include "ADS/sequence/List.h"
      #include <algorithm>
      int main() {
        ADS::List<int> L{3, 1, 2};
        std::ranges::reverse(L);
        int s = 0;
        for (int x : L) s = 10 * s + x;
        return s == 213 ? 0 : 1;
      }
    CPP
    system "cmake", "-S", ".", "-B", "build", *std_cmake_args
    system "cmake", "--build", "build"
    system "./build/use"
  end
end
