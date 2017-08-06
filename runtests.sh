
FUSI="./fusi"
TESTS_DIR="./tests"

n_tests=0
n_oks=0
n_fails=0
failed=""

for test_dir in "$TESTS_DIR"/*; do
    ((n_tests++))

    test=$(basename "$test_dir")

    echo "RUNNING TEST $n_tests: $test"

    expected=$(cat "$test_dir"/out.fus)
    result=$("$FUSI" "$test_dir"/in.fus)
    returned=$?

    if test $returned -ne 0; then
        ((n_fails++))
        failed+=" $test"
        echo
        echo "*FAILED $test"
        echo "*RETURN CODE $returned"
        echo
    elif test "$result" = "$expected"; then
        ((n_oks++))
    else
        ((n_fails++))
        failed+=" $test"
        echo
        echo "*FAILED $test"
        echo "*EXPECTED: $expected"
        echo "*RESULT: $result"
        echo
    fi
done

echo
echo "DONE! $n_oks OK OF $n_tests TOTAL"
echo "FAILED:$failed"
