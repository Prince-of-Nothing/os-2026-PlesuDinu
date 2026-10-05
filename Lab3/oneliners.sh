#!/bin/bash
# Run with: bash oneliners.sh   (inside ~/os-lab3, where access.log is)

# Q1. How many requests failed?
grep -c FAIL access.log

# Q2. How many different pages were requested, and which?
cut -d' ' -f5 access.log | sort -u | wc -l ; cut -d' ' -f5 access.log | sort -u

# Q3. How many requests did each page get?
cut -d' ' -f5 access.log | sort | uniq -c

# Q4. Which user(s) have the most failed requests, and how many?
grep FAIL access.log | cut -d' ' -f3 | sort | uniq -c | sort -rn | awk 'NR==1{m=$1} $1==m'

# Q5. Requests by user3, and how many of them failed?
grep -c ' user3 ' access.log ; grep ' user3 ' access.log | grep -c FAIL

# Q6. Last 3 failed requests, only time and user.
grep FAIL access.log | tail -3 | cut -d' ' -f2,3

# Q7. Login shells in /etc/passwd and how many accounts use each.
cut -d: -f7 /etc/passwd | sort | uniq -c | sort -rn

# Q8. ls /etc | wc -l vs ls -l /etc | wc -l: the long listing starts with a "total N" line.
ls /etc | wc -l ; ls -l /etc | wc -l

# Stretch: minute ends in 0 and the request failed.
grep -E ' 10:[0-5]0 .* FAIL ' access.log | wc -l
