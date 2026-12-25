#!/bin/sh
# Run from the project root: sh tests/test_cli.sh

failed=0

expect_error() {
    expected=$1
    shift

    output=$(./app "$@" 2>&1)
    code=$?

    if [ "$code" -ne 1 ]; then
        echo "FAIL: ./app $* -> exit code $code, expected 1"
        failed=1
        return
    fi

    case $output in
        *"$expected"*) ;;
        *)
            echo "FAIL: ./app $* -> missing message '$expected'"
            failed=1
            ;;
    esac
}

expect_error "Unknown argument: --foo" --foo
expect_error "Missing argument for --host" -h
expect_error "Missing argument for --port" -p
expect_error "Invalid port number" -p 0
expect_error "Invalid port number" -p -1
expect_error "Invalid port number" -p 65536
expect_error "Invalid port number" -p abc
expect_error "Invalid port number" -p 8080abc
expect_error "Invalid port number" -p ""

[ "$failed" -eq 0 ] && echo "test_cli: OK"
exit "$failed"
