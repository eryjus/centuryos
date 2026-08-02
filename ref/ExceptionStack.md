# Task Suspend/Resume Stack Layout

While a task swap has severl entry points and several exit points, there is no method to guarantee which methods will be used.  Therefore, all mechanisms must use a homogenious stack layout and structures to save and restore context and there is no guarantees.  Additionally, all methods need to return to the running process via `eret` to be consistent.

Therefore, the entry code needs to prepare the data structures carefully and consistently.  The exit code should be able to be consistent if I have done my job right (I think anyway).


## Element Location

Since the restore logic must consistently find the data from the proper locations, it is important to define what each element is and where to find it.

| Element | Description | Restored From |
|:-------:|:------------|:-------------:|
|   x0    | x0 register, saved on current stack |  `[sp,#24]`   |
|   x1    | x1 register, saved on current stack |  `[sp,#16]`   |
|   x2    | x2 register, saved on current stack |  `[sp, #8]`   |
|   x3    | x3 register, saved on current stack |  `[sp, #0]`   |
|   x4    | x4 register | `cpu[GetCpuCore()].curThread->context.x4` |
|   x5    | x5 register | `cpu[GetCpuCore()].curThread->context.x5` |
|   x6    | x6 register | `cpu[GetCpuCore()].curThread->context.x6` |
|   x7    | x7 register | `cpu[GetCpuCore()].curThread->context.x7` |
|   x8    | x8 register | `cpu[GetCpuCore()].curThread->context.x8` |
|   x9    | x9 register | `cpu[GetCpuCore()].curThread->context.x9` |
|   x10    | x10 register | `cpu[GetCpuCore()].curThread->context.x10` |
|   x11    | x11 register | `cpu[GetCpuCore()].curThread->context.x11` |
|   x12    | x12 register | `cpu[GetCpuCore()].curThread->context.x12` |
|   x13    | x13 register | `cpu[GetCpuCore()].curThread->context.x13` |
|   x14    | x14 register | `cpu[GetCpuCore()].curThread->context.x14` |
|   x15    | x15 register | `cpu[GetCpuCore()].curThread->context.x15` |
|   x16    | x16 register | `cpu[GetCpuCore()].curThread->context.x16` |
|   x17    | x17 register | `cpu[GetCpuCore()].curThread->context.x17` |
|   x18    | x18 register | `cpu[GetCpuCore()].curThread->context.x18` |
|   x19    | x19 register | `cpu[GetCpuCore()].curThread->context.x19` |
|   x20    | x20 register | `cpu[GetCpuCore()].curThread->context.x20` |
|   x21    | x21 register | `cpu[GetCpuCore()].curThread->context.x21` |
|   x22    | x22 register | `cpu[GetCpuCore()].curThread->context.x22` |
|   x23    | x23 register | `cpu[GetCpuCore()].curThread->context.x23` |
|   x24    | x24 register | `cpu[GetCpuCore()].curThread->context.x24` |
|   x25    | x25 register | `cpu[GetCpuCore()].curThread->context.x25` |
|   x26    | x26 register | `cpu[GetCpuCore()].curThread->context.x26` |
|   x27    | x27 register | `cpu[GetCpuCore()].curThread->context.x27` |
|   x28    | x28 register | `cpu[GetCpuCore()].curThread->context.x28` |
|   x29    | x29 register | `cpu[GetCpuCore()].curThread->context.x29` |
|   x30    | x30 register | `cpu[GetCpuCore()].curThread->context.x30` |
|  sp_el0  | sp from EL0, in user mode | `cpu[GetCpuCore()].curThread->context.sp_el0` |
|  sp_el1  | sp from EL1, reference point for x0 to x3 | `cpu[GetCpuCore()].curThread->context.sp_el1` |
|  elr_el1 | elr from EL1, the return point to the running task | `cpu[GetCpuCore()].curThread->context.elr_el1` |
| spsr_el1 | spsr from EL1, the status register of the running task | `cpu[GetCpuCore()].curThread->context.spsr_el1` |

