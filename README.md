# Operating System based on NachOS

This repository contains the source code for an emulated operating system based on [NachOS](https://en.wikipedia.org/wiki/Not_Another_Completely_Heuristic_Operating_System), built as a [Programming Project](https://m1-mosig.gricad-pages.univ-grenoble-alpes.fr/elective_courses/Project_OS.pdf) at Université Grenoble Alpes.

## Features

Our OS implements the following functionalities:

- Synchronous console input/output;
- User-level multithreading, including user-level semaphores for synchronization;
- Multiprogramming, allowing processes to [spawn new processes and wait](https://en.wikipedia.org/wiki/Fork%E2%80%93join_model) (join) on them;
- A Unix-like hierarchical file system with support for very small and very large files;
- A partial implementation of a network stack for reliable message transfer;
- A partial port of [Doom](https://en.wikipedia.org/wiki/Doom_(1993_video_game)) as a user space program based on [doomgeneric](https://github.com/ozkl/doomgeneric).

## Authors

In alphabetical order:

- Jon Goikoetxea
- [Kyu-Sub Hwang](https://github.com/Kyusub-Hwang)
- [Kimia Khademlou](https://github.com/kimiakmh)
- [Andy Lebreton](https://github.com/HandyyWeb/)
