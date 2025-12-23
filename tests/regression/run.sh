SRC=../../src
SIM=${SRC}/dag_queues
FAIL=exit
#FAIL='echo Failed'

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
    echo $? >> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log Ref/${PREFIX}.log || ${FAIL} 
    diff -u Res/${PREFIX}.err Ref/${PREFIX}.err || ${FAIL}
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
    echo $? >> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log SFailRef/${PREFIX}.log || ${FAIL} 
    diff -u Res/${PREFIX}.err SFailRef/${PREFIX}.err || ${FAIL}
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
    echo $? >> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log SlottedRef/${PREFIX}.log || ${FAIL}
    diff -u Res/${PREFIX}.err SlottedRef/${PREFIX}.err || ${FAIL}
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
    echo $? >> ResRestart/${T}.err
    diff -u ResRestart/${T}.log RefRestart/${T}.log || ${FAIL}
    diff -u ResRestart/${T}.err RefRestart/${T}.err || ${FAIL}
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
  diff -u ${output_file1} ${output_file2} || ${FAIL} 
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
    echo $? >> Res/${PREFIX}.err
    diff -u Res/${PREFIX}.log CloneRef/${PREFIX}.log || ${FAIL} 
    diff -u Res/${PREFIX}.err CloneRef/${PREFIX}.err || ${FAIL}
    clone_check Res/${PREFIX}.log
   done
}

cdf_write_test() {
  rm -rf Res
  mkdir Res
  echo testing the generation of output files
  ${SIM} -r -s 1 -l 6000 -f 0.05 -o Res/test -O Res/test.txt Dots/test.dot > Res/test.log 2> Res/test.err
  echo $? >> Res/test.err
  diff -u Res/test.json Ref/test.json || ${FAIL} 
  diff -u Res/test.txt  Ref/test.txt  || ${FAIL}
  diff -u Res/test.err  Ref/test.err  || ${FAIL}
}

dkw_confidence_test() {
  rm -rf Res
  mkdir Res
  echo testing DKV confidence bands
  ${SIM} -r -s 1 -l 6000000 -f 0.05 -e 0.99 Dots/test.dot > Res/test.log 2> Res/test.err
  echo $? >> Res/test.err
  diff -u Res/test.log Ref/test-dkw.log || ${FAIL} 
  diff -u Res/test.err Ref/test-dkw.err || ${FAIL}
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

scheduling_test() {
  CONFIG_FILES=../scheduling/config_files
  T=test_complex
  echo running the scheduling tests on ${T}
  S_TESTS="test_scheduled t1 t2"
  for CFG in ${S_TESTS}
   do
    echo "\t testing ${CFG}..."
    ../scheduling/dag_ftrtc -s ${CONFIG_FILES}/${CFG}.cfg ${CONFIG_FILES}/${T}.dot ${CONFIG_FILES}/client.txt > Res/${T}-${CFG}.log 2> Res/${T}-${CFG}.err
    echo $? >> Res/${PREFIX}.err
    diff -u Res/${T}-${CFG}.log SchedRef/${T}-${CFG}.log || ${FAIL} 
    diff -u Res/${T}-${CFG}.err SchedRef/${T}-${CFG}.err || ${FAIL}
   done
}

validation_test() {
  rm -rf Res
  mkdir Res
  echo testing validation warnings and errors
  # Test 0: only dot file
  ${SIM} -r -s 1 -l 100 ValidationDots/validation_test.dot > Res/validation_test0.log 2> Res/validation_test0.err
  echo $? >> Res/validation_test0.err
  diff -u Res/validation_test0.log Ref/validation_test0.log || ${FAIL}
  diff -u Res/validation_test0.err Ref/validation_test0.err || ${FAIL}
  # Test 1: Multiserver mode with reliability type (WARNING: multiserver mode with reliability type)
  ${SIM} -r -s 1 -m -l 100 ValidationDots/validation_test.dot > Res/validation_test1.log 2> Res/validation_test1.err
  echo $? >> Res/validation_test1.err
  diff -u Res/validation_test1.log Ref/validation_test1.log || ${FAIL}
  diff -u Res/validation_test1.err Ref/validation_test1.err || ${FAIL}
  # Test 2: Global state delays without state type (WARNING: global state delays set but no -T state type)
  ${SIM} -r -s 1 -S 5 -G 3 -l 100 ValidationDots/validation_test.dot > Res/validation_test2.log 2> Res/validation_test2.err
  echo $? >> Res/validation_test2.err
  diff -u Res/validation_test2.log Ref/validation_test2.log || ${FAIL}
  diff -u Res/validation_test2.err Ref/validation_test2.err || ${FAIL}
  # Test 3: State fail without state configuration (WARNING: -F state_fail enabled but no state configuration)
  ${SIM} -r -s 1 -F -l 100 ValidationDots/validation_test.dot > Res/validation_test3.log 2> Res/validation_test3.err
  echo $? >> Res/validation_test3.err
  diff -u Res/validation_test3.log Ref/validation_test3.log || ${FAIL}
  diff -u Res/validation_test3.err Ref/validation_test3.err || ${FAIL}
  # Test 4: All validation errors and warnings together
  ${SIM} -m -S 5 -G 3 -F -l 100 ValidationDots/validation_test.dot > Res/validation_test4.log 2> Res/validation_test4.err
  echo $? >> Res/validation_test4.err
  diff -u Res/validation_test4.log Ref/validation_test4.log || ${FAIL}
  diff -u Res/validation_test4.err Ref/validation_test4.err || ${FAIL}
  # Test other ValidationDots error conditions
  for F in pmf_sum_error pmf_too_big missing_c_pmf no_such_node invalid_syntax
  do
    echo "\t testing ValidationDots/${F}.dot ${F}..."
    ${SIM} -r -s 1 -l 100 ValidationDots/${F}.dot > Res/${F}.log 2> Res/${F}.err
    echo $? >> Res/${F}.err
    diff -u Res/${F}.log Ref/${F}.log || ${FAIL}
    diff -u Res/${F}.err Ref/${F}.err || ${FAIL}
  done
}

#cdf_write_test

#dkw_confidence_test

TESTS=${TESTS:-"simple long sticky semisticky restart slotted state_fail clone validation cdf_write dkw_confidence"}

for T in ${TESTS}
 do
  echo -n "${T}_test: "
  ${T}_test
 done

echo All tests passed succesfully!!!
