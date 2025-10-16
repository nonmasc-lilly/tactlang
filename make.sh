


EFLAGS="-ffunction-sections -fdata-sections -Wl,--gc-sections"

while getopts "TD" arg; do
        case $arg in
        T)
                TEST="true"
                ;;
        D)
                EFLAGS="-g"
                DEBUG="true"
                ;;
        esac
done

gcc -std=c99 -Wpedantic $EFLAGS -o "test/tactlang" "src/main.c"

[ "$TEST" = "true" ] \
&& [ "$DEBUG" = "true" ] &&\
        valgrind --leak-check=full "test/tactlang" "test/test.tact" "test/test.asm" &&\
        fasm "test/test.asm" "test/test" &&\
        gdb "test/test"

[ "$TEST" = "true" ] \
&& [ "$DEBUG" = "" ] &&\
        "test/tactlang" "test/test.tact" "test/test.asm"
        fasm "test/test.asm" "test/test" &&\
        "test/test"
