```text
Compresso/
├── Makefile
├── README.md
├── PLAN.md
├── main.cpp                 CLI: compresso c|x <input> <output>
├── include/
│   ├── ds/                  our own data structures (templates, headers only)
│   │   ├── LinkedList.h
│   │   ├── Stack.h
│   │   ├── Queue.h
│   │   ├── MinHeap.h
│   │   ├── HashMap.h
│   │   ├── NaryTree.h
│   │   └── Graph.h
│   ├── core/
│   │   ├── HuffmanTree.h
│   │   ├── BitIO.h
│   │   ├── ArchiveFormat.h
│   │   ├── Compressor.h
│   │   └── Extractor.h
│   └── utils/
│       ├── Sorting.h
│       ├── CRC32.h
│       └── FileUtils.h
├── src/                     .cpp files for the non-template code above
│   ├── core/
│   └── utils/
├── tests/                   one test file per component
└── samples/                 small files and folders to try things on
```
