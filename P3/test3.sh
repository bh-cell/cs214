# More wildcard testing using wild_test directory

pwd
cd wild_test # (from P3)
pwd
echo *.txt          # -> prints all file names ending in .txt except hidden files like .hidden.txt (a.txt b.txt c.txt)
echo foo*           # -> prints all file names starting in foo (foo1bar foo2bar foo3baz)
echo foo*bar        # -> prints all file names starting in foo and ending in bar (foo1bar foo2bar)
echo *.txt *bar     # -> prints all file names ending in .txt and .bar (a.txt b.txt c.txt foo1bar foo2bar)
echo *fewaffwe      # -> prints *fewaffwe since no file names match the pattern "fewaffwe"

pwd
cd .. # (from wild_test)
pwd
echo wild_test/*.txt                   # -> prints all file names in directory wild_test ending with .txt except hidden files (wild_test/a.txt wild_test/b.txt wild_test/c.txt)
echo wild_test/foo* wild_test/foo*baz  # -> prints all file names in directory wild_test ending with .txt except hidden files (wild_test/foo1bar wild_test/foo2bar wild_test/foo1bar wild_test/foo2bar)