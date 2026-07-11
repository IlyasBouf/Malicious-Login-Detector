Malicious Login Detector
A C program that parses a CSV of login attempts (dataset.csv) and flags suspicious or malicious users based on failed-login patterns, blacklisted usernames, and IP behavior.
Features:

Detects brute-force attempts via consecutive failed-login streaks
Flags blacklisted usernames using binary search
Classifies users as ATTACKER, SUSPECT, or NORMAL via a decision tree
Groups users sharing the same IP using a BFS graph traversal
Benchmarks linear vs. binary search, and Bubble/Insertion/Quick/Merge sort performance
Interactive console menu: view raw history, analyze a specific user, view the classification table, view the IP-link graph, or reload the CSV

Data structures used: linked list, array, stack, queue, binary tree, graph
