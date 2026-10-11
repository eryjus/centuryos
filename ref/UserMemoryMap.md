# User Memory Map

This page shows the memory map for user-space.  This space will be the same for all user-space processes, each with their own dedicated virtual memory space.

| Region        | Start        | Typical size / notes                               |
|:-------------:|:------------:|:---------------------------------------------------|
| Null + guard  | 0x0000_0000  | At least 1 page, preferably 16–64 KB               |
| Text          | 0x0001_0000  | Fixed load address for first processes             |
| Data / BSS    | after text   | Page-aligned                                       |
| Heap          | after BSS    | Grows up via brk / simple allocator                |
| Stack         | 0x7080_0000  | 1–8 MB initial, grows down; initial is 0x8000_0000 |
| High reserved | 0x8000_0000+ | Leave free for later mmap / large objects          |


