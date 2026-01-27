set -e

BASE=$(realpath $(dirname $0))/..
COLOR_START="\033[1;36m"
COLOR_END="\033[0m"

build() {
  make -C${BASE}/src allclean
  make -C${BASE}/tests/queue allclean
  make -C${BASE}/tests/scheduling allclean
  make -C${BASE}/src -j8
  make -C${BASE}/tests/queue -j8
  make -C${BASE}/tests/scheduling -j8
}

run_regtest() {
  cd ${BASE}/tests/regression
  exec 3>&1
  regtest_time=$({ time sh run.sh >&3; } 2>&1) 3>&1
  cd ${BASE}
}

echo Optimized build
CPPFLAGS="-DNDEBUG -DUNSAFE_CAST" CXXFLAGS="-O3 $F" CFLAGS="$F" build

echo Running the optimized build
run_regtest
echo It executed in ${regtest_time}
optimized_time=${regtest_time}


echo Standard build
CXXFLAGS="$F" CFLAGS="$F" build

echo Running the standard build
run_regtest
echo It executed in ${regtest_time}
standard_time=${regtest_time}


echo Debug build
CFLAGS="$F -fsanitize=address" CXXFLAGS="$F -fsanitize=address" LDFLAGS="-fsanitize=address" build

echo Running the debug build
run_regtest
echo It executed in ${regtest_time}
debug_time=${regtest_time}


echo -e ${COLOR_START}
echo Summing up:
echo Optimized: ${optimized_time}
echo Standard:  ${standard_time}
echo Debug:     ${debug_time}
echo -e ${COLOR_END}
