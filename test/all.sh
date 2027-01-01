#!/bin/sh
set -e

#--------------------------------------------------------------------------------------------------
# Settings
#--------------------------------------------------------------------------------------------------

build="build/test"

# NOTE: The maximum slowdown in percents.
threshold="10"

#--------------------------------------------------------------------------------------------------
# Functions
#--------------------------------------------------------------------------------------------------

# NOTE: Like an application, we deploy the QML of Sky before loading it.
deployQml()
{
    mode="$1"

    path="build/$1/qml/$2"

    defines="$3"

    shift 3

    rm -rf   $path
    mkdir -p $path

    bin/deployer $path "QtQuick QtMultimedia" $path.qrc "QT_6 QT_NEW $defines" "$@" > /dev/null

    if [ $mode != "coverage" ]; then return; fi

    # NOTE: gcovr can't read QML, so each function adds its name to the 'covered' object.
    for file in "$@"; do

        name=${file#src/}

        sed -i -E "/\{ *\}$/! {
            /function [A-Za-z0-9]+ *\([^)]*\) *$/ N
            s@function ([A-Za-z0-9]+) *\([^)]*\)[ \n]*\{@& covered['${name%.qml}.\1'] = 1;@
        }" $path/$(basename $file)
    done
}

runTests()
{
    deployQml $1 components DESKTOP test/SkQml/components/Main.qml src/SkyBase/*.qml \
                                    src/SkyComponents/*.qml src/SkyPresentation/*.qml

    deployQml $1 touch MOBILE test/SkQml/touch/Main.qml src/SkyBase/*.qml src/SkyTouch/*.qml

    result=0

    for path in test/Sk*; do

        # NOTE: The benchmarks run once, we only measure them in runBenchmarks.
        # NOTE: When a module fails we still run the next ones.
        build/$1/Test${path#test/Sk} -iterations 1 || result=1
    done

    return $result
}

runBenchmarks()
{
    for file in $(grep -l QBENCHMARK test/Sk*/*.cpp); do

        class=$(basename $file .cpp)

        module=$(basename $(dirname $file))

        functions=$(sed -n "s/^void $class::\(bench[A-Za-z0-9]*\)().*/\1/p" $file)

        SK_TEST=$class $build/Test${module#Sk} $functions -callgrind -o $build/bench.csv,csv

        # NOTE: Columns are function, tag, metric and value.
        tr -d '"' < $build/bench.csv | awk -F, -v class=$class '

            { print class "\t" $1 ($2 ? "(" $2 ")" : "") "\t" $4 }
        '
    done
}

checkBenchmarks()
{
    awk -F "\t" -v threshold=$threshold '

        NR == FNR { values[$1 $2] = $3; next }

        !(($1 $2) in values) { print $0 "\tNEW"; next }

        {
            percent = ($3 / values[$1 $2] - 1) * 100

            printf "%s\t%+.1f%%\n", $0, percent

            if (percent > threshold) result = 1
        }

        END { exit result }

    ' test/benchmark.tsv $1
}

# NOTE: The functions that we don't call are in build/coverage.
checkCoverageQml()
{
    grep -hoE "covered\['$1/[^']+" build/coverage/qml/*/*.qml | cut -c 10- | sort -u | \
    awk -v module=$1 -v minimum=$2 '

        NR == FNR { covered[$0]; next }

        { total++ }

        $0 in covered { count++; next }

        { print > "build/coverage/" module ".txt" }

        END {
            percent = count / total * 100

            printf "%s\t%d of %d functions, %.1f%%\n", module, count, total, percent

            if (percent < minimum) exit 1
        }

    ' build/coverage/qml/covered.txt -
}

checkCoverage()
{
    while read module functions lines; do

        # NOTE: The QML has no lines, and its folders start with 'Sky'.
        if [ "$lines" = "" ]; then

            checkCoverageQml $module $functions

            continue
        fi

        mkdir -p build/coverage/$module

        gcovr --root . --filter "src/$module/src/" --exclude ".*/3rdparty/.*" \
              --fail-under-function $functions --fail-under-line $lines \
              --txt --txt-summary \
              --html-details build/coverage/$module/index.html build/src/$module

    done < test/coverage.tsv
}

#--------------------------------------------------------------------------------------------------
# Syntax
#--------------------------------------------------------------------------------------------------

if [ $# != 1 ] || [ $1 != "test" -a $1 != "bench" -a $1 != "coverage" ]; then

    echo "Usage: all <test | bench | coverage>"

    exit 1
fi

#--------------------------------------------------------------------------------------------------
# Configuration
#--------------------------------------------------------------------------------------------------

export PATH="$PWD/lib:$PATH"

export LD_LIBRARY_PATH="$PWD/lib"
export DYLD_LIBRARY_PATH="$PWD/lib"

export QT_QPA_PLATFORM="offscreen"

# NOTE: This draws the items without a GPU.
export QT_QUICK_BACKEND="software"

# NOTE: The instruction counts have to be the same on each run.
export QT_HASH_SEED="0"

# NOTE: This always compiles the QML, like the first run of an application.
export QML_DISABLE_DISK_CACHE="1"

# NOTE Windows: Qt Test has no output without a console.
export QT_FORCE_STDERR_LOGGING="1"

#--------------------------------------------------------------------------------------------------
# Run
#--------------------------------------------------------------------------------------------------

if [ $1 = "bench" ]; then

    # NOTE: The JIT depends on the timing, so we can't count its instructions.
    export QV4_FORCE_INTERPRETER="1"

    runBenchmarks > $build/benchmark.tsv

    checkBenchmarks $build/benchmark.tsv
else
    runTests $1

    if [ $1 = "coverage" ]; then

        checkCoverage
    fi
fi
