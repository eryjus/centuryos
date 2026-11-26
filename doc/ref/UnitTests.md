# Unit Tests for CenturyOS

This note keeps track of each of the unit tests which are built into the kernel test fixture and what parts each tests.


| Test     | Category  | Description |
|:--------:|:---------:|:------------|
| tst00001 | Processes | Tests the scheduler across several different run durations. |
| tst00002 | PMM       | Tests allocating and freeing frame against the starting and ending states. |
| tst00003 | Processes | Tests the reaping of kernel process memory and returning to the PMM. |
| tst00004 | Processes | Tests the reaping of user process memory and returning to the PMM. |

