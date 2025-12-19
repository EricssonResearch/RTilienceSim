set -e

BASE=$(realpath $(dirname $0))/..

export LDFLAGS="--coverage -fprofile-abs-path"
export CXXFLAGS="--coverage -fprofile-abs-path"
export CFLAGS="--coverage -fprofile-abs-path"
make -C${BASE}/src allclean
make -C${BASE}/tests/queue allclean
make -C${BASE}/src -j8
make -C${BASE}/tests/queue -j8
cd ${BASE}/tests/regression
sh run.sh
cd ${BASE}
pwd
rm -rf Output
mkdir Output
mv src/*.gcda Output
mv src/*.gcno Output
mv lib/queue/*.gcda Output
mv lib/queue/*.gcno Output
mv lib/base/*.gcda Output
mv lib/base/*.gcno Output
mv tests/queue/*.gcda Output
mv tests/queue/*.gcno Output
cd Output

lcov --directory . --capture --exclude "/usr/*" --output-file coverage.info
genhtml coverage.info --output-directory html_report

