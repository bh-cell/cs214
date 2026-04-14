echo hello | tr a-z A-Z | wc -c
echo foo*bar > out.txt
cat < out.txt | wc -w
pwd | cat
false | true | echo done