
FUSI="./fusi"
TESTS_DIR="./tests"
LIB_DIR="./lib"
NOLIB=""
NOTEST=""

for opt in $@; do
    case "$opt" in
        -h|--help)
            echo "Run the Functious test suite."
            echo "By default, searches for tests in $LIB_DIR and $TESTS_DIR/*."
            echo "A test is a .fus file."
            echo "Options:"
            echo ""
            echo "  -h --help     This help message"
            echo "     --nolib    Don't search for tests in $LIB_DIR"
            echo "     --notest   Don't search for tests in $TESTS_DIR/*"
            exit 0
        ;;
        --nolib) NOLIB="y" ;;
        --notest) NOTEST="y" ;;
        *)
            echo "Unrecognized option: $opt"
            exit 1
        ;;
    esac
done

TEST_DIRS=""
if test ! $NOTEST; then TEST_DIRS="$TEST_DIRS $TESTS_DIR/*"; fi
if test ! $NOLIB; then TEST_DIRS="$TEST_DIRS $LIB_DIR"; fi

n_tests=0
n_oks=0
n_fails=0
failed=""

for fustest_dir in $TEST_DIRS; do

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
