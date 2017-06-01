
src_fnames() {
    PREFIX=$1
    shift
    for FNAME in $@; do
        echo "$PREFIX/$FNAME.c"
    done
}
