# Application Binary Interface (ABI) for CenturyOS

## Supervisor Calls (SVC)

Supervisor calls will be handled such that the service number is passed as the immediate for the `SVC` assembly instruction.  The table below will illustrate these OS service numbers.

| Nbr | Constant Name | Service Name                | Param 1 (x0) | Param 2 (x1) | Param 3 (x2) | Param 4 (x3) |
|:---:|:-------------:|:----------------------------|:------------:|:------------:|:------------:|:------------:|
|  1  | `SVC_EXIT`    | Exit Process                | status       | N/A          | N/A          | N/A          |


### `SVC_EXIT`

Intended to mimic `man 2 exit`.  The status parameter is truncated to the least significant 8-bits by `status & 0xff`, which is the value stored in the `ProcessControlBlock_t::exitStatus`.

`SVC_EXIT` does not return.