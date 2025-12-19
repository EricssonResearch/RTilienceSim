set -e

SRC=../../src
SIM=${SRC}/dag_queues

test() {
  FILES=$(ls $1)
  SIM_LEN=$2

  rm -rf Res
  mkdir Res
  echo running dag_queues in $1 with len $2:
  for F in ${FILES}
   do
    PREFIX=${F%.*}
    echo "\t testing $1/${F} ${PREFIX}..."
    ${SIM} -r -s 1 -l ${SIM_LEN} $1/${F} > Res/${PREFIX}.log 2> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log Ref/${PREFIX}.log #|| exit
    diff -u Res/${PREFIX}.err Ref/${PREFIX}.err #|| exit
   done
}

state_fail_tests() {
  FILES=$(ls $1)
  SIM_LEN=$2

  rm -rf Res
  mkdir Res
  echo running dag_queues in $1 with len $2:
  for F in ${FILES}
   do
    PREFIX=${F%.*}
    echo "\t testing $1/${F} ${PREFIX}..."
    ${SIM} -r -s 1 -l ${SIM_LEN} -F $1/${F} > Res/${PREFIX}.log 2> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log SFailRef/${PREFIX}.log #|| exit
    diff -u Res/${PREFIX}.err SFailRef/${PREFIX}.err #|| exit
   done
}

slotted_tests() {
  FILES=$(ls $1)
  SIM_LEN=$2

  rm -rf Res
  mkdir Res
  echo running dag_queues in $1 with len $2:
  for F in ${FILES}
   do
    PREFIX=${F%.*}
    echo "\t testing $1/${F} ${PREFIX}..."
    ${SIM} -r -s 1 -l ${SIM_LEN} -x $1/${F} > Res/${PREFIX}.log 2> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log SlottedRef/${PREFIX}.log #|| exit
    diff -u Res/${PREFIX}.err SlottedRef/${PREFIX}.err #|| exit
   done
}

restart_test() {
  rm -rf ResRestart
  mkdir  ResRestart
  TESTS="balancetest single tandem"
  for T in ${TESTS}
   do
    echo running ${T}_restart...
    ../queue/${T}_restart > ResRestart/${T}.log 2> ResRestart/${T}.err
    diff -u ResRestart/${T}.log RefRestart/${T}.log #|| exit
    diff -u ResRestart/${T}.err RefRestart/${T}.err #|| exit
   done
}

clone_check() {
  input_file=$1
  output_file1=/tmp/segment_1.txt
  output_file2=/tmp/segment_2.txt

  found=0
  capture=0

  rm -f ${output_file1}
  rm -f ${output_file2}

  while IFS= read -r line; do
    case "$line" in
      *Received*)
        found=$((found + 1))
        if [ "$found" -eq 1 ]; then
          capture=1
        elif [ "$found" -eq 2 ]; then
          capture=2
        else
          break
        fi
        ;;
    esac

    if [ "$capture" -eq 1 ]; then
        printf '%s\n' "$line" >> ${output_file1}
    fi
    if [ "$capture" -eq 2 ]; then
        printf '%s\n' "$line" >> ${output_file2}
    fi
  done < "$input_file"
  diff -u ${output_file1} ${output_file2}
}

clone_tests() {
  FILES=$(ls $1)
  SIM_LEN=$2

  rm -rf Res
  mkdir Res
  echo running dag_queues with clone in $1 with len $2:
  for F in ${FILES}
   do
    PREFIX=${F%.*}
    echo "\t testing $1/${F} ${PREFIX}..."
    ${SIM} -C 1000 -r -s 1 -l ${SIM_LEN} $1/${F} > Res/${PREFIX}.log 2> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log CloneRef/${PREFIX}.log #|| exit
    diff -u Res/${PREFIX}.err CloneRef/${PREFIX}.err #|| exit
    clone_check Res/${PREFIX}.log
   done
}

cdf_write_test() {
  rm -rf Res
  mkdir Res
  echo testing the generation of output files
  ${SIM} -r -s 1 -l 6000 -f 0.05 -o Res/test -O Res/test.txt Dots/test.dot > Res/test.log 2> Res/test.err
  diff -u Res/test.json Ref/test.json
  diff -u Res/test.txt  Ref/test.txt
}

dkw_confidence_test() {
  rm -rf Res
  mkdir Res
  echo testing DKV confidence bands
  ${SIM} -r -s 1 -l 6000000 -f 0.05 -e 0.99 Dots/test.dot > Res/test.log 2> Res/test.err
  diff -u Res/test.log Ref/test-dkw.log
  diff -u Res/test.err Ref/test-dkw.err
}

simple_test() {
  test Dots 600000
}

long_test() {
  test LongDots 6000
}

sticky_test() {
  test StickyDots 600000
}

semisticky_test() {
  test SemiStickyDots 600000
}
#restart_test

slotted_test() {
  slotted_tests Dots 60000
}

state_fail_test() {
  state_fail_tests LongDots 6000
}

clone_test() {
  clone_tests Dots 60000
}

#cdf_write_test

#dkw_confidence_test

TESTS=${TESTS:-"simple long sticky semisticky restart slotted state_fail clone cdf_write dkw_confidence"}

for T in ${TESTS}
 do
  echo -n "${T}_test: "
  ${T}_test
 done

echo All tests passed succesfully!!!
