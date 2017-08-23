
FUSI="./fusi"
FUSTESTS_DIR="./fustests"

n_tests=0
n_oks=0
n_fails=0
failed=""

for fustest_dir in "$FUSTESTS_DIR"/*; do
    suite=$(basename "$fustest_dir")
    # echo "RUNNING TEST SUITE: $suite"

    for fustest in "$fustest_dir"/*.fus; do
        ((n_tests++))

        test=$(basename "$fustest")
        echo "RUNNING TEST $n_tests: $fustest"

        test_type=""

        if test -f "$fustest".exit_code; then
            test_type="compare_exit_code"
            expected=$(cat "$fustest".exit_code)
        elif test -f "$fustest".out; then
            test_type="compare_out"
            expected=$(cat "$fustest".out)
        else
            test_type="require_success"
            expected=""
        fi

        result=$("$FUSI" "$fustest" 2> /dev/null)
        returned=$?

        if test "$test_type" = "compare_out" -a "$returned" -eq 0 -a "$result" = "$expected"; then
            ((n_oks++))
        elif test "$test_type" = "compare_exit_code" -a "$returned" -ne 0 -a "$result" = "$expected"; then
            ((n_oks++))
        elif test "$test_type" = "require_success" -a "$returned" -eq 0; then
            ((n_oks++))
        else
            ((n_fails++))
            failed+=" $test"
            echo
            echo "*FAILED $test"
            echo "*TYPE: $test_type"
            echo "*EXPECTED OUTPUT: $expected"
            echo "*ACTUAL OUTPUT: $result"
            echo "*RETURN CODE: $returned"
            echo
        fi
    done
done

echo
echo "DONE! $n_oks OK OF $n_tests TOTAL"
echo "FAILED:$failed"

exit 0
