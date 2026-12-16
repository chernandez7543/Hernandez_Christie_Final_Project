# Hernandez_Christie_Final_Project
Animation Production Tracker | C++ Data Structures

CS 210 Final Project

Student animation teams need a way to see which shots are in progress, which tasks are blocked, and which shots are ready for review. This C++17 console program tracks shot metadata and revision notes for one film during a single session.

## Build and run

Keep all five source files together. In macOS Terminal or a Linux shell, open this project folder and run:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp production.cpp -o tracker
./tracker
```

Type `help` to see the command list. Commands and task names are lowercase. IDs and sequence labels are single words. Scene titles, shot titles, and revision notes can contain spaces. Deadlines are project days numbered 1–365, and a shot's deadline supplies the priority for its ready tasks.

Paste this sequence into the running program:

```text
scene S01 Chase Rooftop
add S01-003 S01 12 Drifting car
complete S01-003 animation
complete S01-003 layout
complete S01-003 animation
complete S01-003 lighting
submit S01-003
review
list
quit
```

The first animation attempt is rejected. Completing layout, animation, and lighting makes the shot eligible for review.

## Commands

| Command | Purpose |
|---|---|
| `scene ID SEQUENCE TITLE` | Add a scene under a sequence. The sequence is created on first use. |
| `add ID SCENE DAY TITLE` | Add a shot to an existing scene. |
| `list`, `outline` | Show shots in entry order or display the film hierarchy. |
| `scenes [PREFIX]` | Find scene titles that start with a case-sensitive prefix. Omit the prefix to list all scene titles in order. |
| `tasks`, `next` | Show a valid stage order or the earliest-deadline task whose prerequisites are complete. |
| `complete ID TASK`, `undo` | Complete layout, animation, or lighting. Undo the latest eligible completion. Submission locks a shot's production tasks. |
| `submit ID`, `review` | Queue a finished shot or review the oldest submission. |
| `revise ID NOTE`, `revisions ID FIRST LAST` | Add a numbered revision note or show an inclusive revision range. |
| `deadlines DAY` | Print the deadline report from the first entry at or after DAY. |
| `help`, `quit` | Display command formats or exit. End-of-file also exits. |

## Data structures and algorithms

| Structure | Use |

| Linked list | Preserve shot entry order and the order within each scene. |
| Hash table | Look up shot records by ID and reject duplicates. |
| Stack | Undo eligible task completions in reverse order. |
| Queue | Review the earliest submitted shot first. |
| General tree | Display film, sequences, scenes, and shots in their hierarchy. |
| AVL tree | Index scene titles for ordered, case-sensitive prefix queries. |
| Min-heap | Choose the ready task with the earliest deadline. Ties use shot ID and task order. |
| Treap | Maintain numbered revision notes and retrieve an inclusive range. |
| Directed graph | Represent task prerequisites and compute a topological order. |
| Insertion sort and binary search | Sort a deadline snapshot, then find its first matching day. |

`main.cpp` drives the console. `production.hpp` and `production.cpp` implement command handling, task prerequisites, scheduling, and review. `shot_catalog.hpp` contains the catalog and outline. `indexes.hpp` implements the AVL tree and treap.

## Tests

```sh
sh tests/run_tests.sh
```

The tests compile in C++17 with warnings treated as errors, run four input files, and compare every output line with its expected result. Test coverage includes FIFO review, prerequisite rejection, undo, duplicate and malformed input, prefix and revision-range searches, deadline ties, and dates with no matches. The recorded workflow run is in `tests/workflow.actual.txt`.

Records live in memory. The task graph has three fixed stages. The program stores text metadata and revision notes. Possible extensions include saving and reopening a project, configurable stages, and links to production assets.

Resources - Used ChatGPT as a resource and to fix errors. 
