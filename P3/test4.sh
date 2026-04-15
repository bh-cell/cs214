# =========================
# BASIC COMMAND EXECUTION
# =========================

echo hello world
pwd
whoami


# =========================
# BUILTINS
# =========================

pwd
cd ..
pwd
cd ~
pwd

which ls

# invalid which cases
which exit
which
which cd
which fakecommand

# =========================
# PIPE TESTS
# =========================

echo hello | wc -l
echo -e "a\nb\nc" | wc -l 
seq 1 5 | wc -l
ls | wc -l
whoami | wc -c

# multi-stage pipeline
echo -e "one\ntwo\nthree" | grep two | wc -l

# =========================
# REDIRECTION
# =========================

wc -l < /etc/passwd
cat < /etc/passwd | wc -l
wc -l < /etc/passwd | wc -l

echo hello world > tmp.txt
cat < tmp.txt > tmp.out
cat tmp.out


echo hello people > tmp.txt
cat > tmp.out < tmp.txt
cat tmp.out

pwd > tmp.txt | cat tmp.txt
which ls > tmp.txt | cat tmp.txt

rm tmp.txt tmp.out

# =========================
# EXIT HANDLING
# =========================

echo start | exit
echo should_not_run # should not run