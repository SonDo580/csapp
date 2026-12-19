# Mechanisms in procedures

- **Passing control**:
  - To beginning of procedure code
  - Back to return point
- **Passing data**:
  - Procedure arguments
  - Return value
- **Memory management**:
  - Allocate during procedure execution
  - Deallocate upon return
- Mechanisms all implemented with machine instructions

# x86-64 stack

- Region of memory managed with stack discipline
- Grows toward lower addresses
- Register `%rsp` contains lowest stack address _(address of top element)_

## Push

- `pushq Src`
  - Fetch operand at `Src`
  - Decrement `%rsp` by 8
  - Write operand at address given by `%rsp`

## Pop

- `popq Dest`
  - Read value at address given by `%rsp`
  - Increment `%rsp` by 8
  - Store value at `Dest` (must be register)

# Code example

```c
void multstore(long x, long y, long *dest) {
    long t = mult2(x, y);
    *dest = t;
}

long mult2(long a, long b) {
    long s = a * b;
    return s;
}
```

```s
0000000000400540 <multstore>:
  400540: push %rbx             # Save %rbx
  400541: mov %rdx,%rbx         # Save dest
  400544: callq 400550 <mult2>  # mult2(x,y)
  400549: mov %rax,(%rbx)       # Save at dest
  40054c: pop %rbx              # Restore %rbx
  40054d: retq                  # Return

0000000000400550 <mult2>:
  400550: mov %rdi,%rax      # a
  400553: imul %rsi,%rax     # a * b
  400557: retq               # Return
```

# Procedure control flow

- Use stack to support procedure call and return
- **Procedure call**: `call label`
  - Push return address on stack
  - Jump to label
- **Return address**:
  - Address of the next instruction right after call
- **Procedure return**: `ret`
  - Pop address from stack
  - Jump to address

## Control flow example #1

```s
0000000000400540 <multstore>:
  ...
  400544: callq 400550 <mult2>
  400549: mov %rax,(%rbx)
  ...
```

- Stack:

```
0x130 | ... |
0x128 | ... |
0x120 | ... |
```

- Registers:

```
%rsp | 0x120    |
%rip | 0x400544 |
```

## Control flow example #2

```s
0000000000400540 <multstore>:
  ...
  400544: callq 400550 <mult2>
  400549: mov %rax,(%rbx)
  ...

0000000000400550 <mult2>:
  400550: mov %rdi,%rax
  ...
```

- Stack:

```
0x130 | ...      |
0x128 | ...      |
0x120 | ...      |
0x118 | 0x400549 |
```

- Registers:

```
%rsp | 0x118    |
%rip | 0x400550 |
```

## Control flow example #3

```s
0000000000400540 <multstore>:
  ...
  400544: callq 400550 <mult2>
  400549: mov %rax,(%rbx)
  ...

0000000000400550 <mult2>:
  400550: mov %rdi,%rax
  ...
  400557: retq
```

- Stack:

```
0x130 | ...      |
0x128 | ...      |
0x120 | ...      |
0x118 | 0x400549 |
```

- Registers:

```
%rsp | 0x118    |
%rip | 0x400557 |
```

## Control flow example #4

```s
0000000000400540 <multstore>:
  ...
  400544: callq 400550 <mult2>
  400549: mov %rax,(%rbx)
  ...
```

- Stack:

```
0x130 | ...      |
0x128 | ...      |
0x120 | ...      |
```

- Registers:

```
%rsp | 0x120    |
%rip | 0x400549 |
```

# Procedure data flow

- Registers:
  - First 6 arguments: %rdi, %rsi, %rdx, %rcx, %r8, %r9
  - Return value: %rax
- Stack:
  - arg 7 -> arg n:
    - stored in caller's frame, at higher addresses than return address
    - pushed right-to-left, so arg 7 ends up right next to return address
  - only allocate stack space when needed

## Data flow examples

```c
void multstore (long x, long y, long *dest)
{
  long t = mult2(x, y);
  *dest = t;
}

long mult2 (long a, long b)
{
  long s = a * b;
  return s;
}
```

```s
0000000000400540 <multstore>:
# x in %rdi, y in %rsi, dest in %rdx
  400540: push %rbx             # Save %rbx
  400541: mov %rdx,%rbx         # Save dest
  400544: callq 400550 <mult2>  # mult2(x,y)
# t in %rax
  400549: mov %rax,(%rbx)       # Save at dest
  40054c: pop %rbx              # Restore %rbx
  40054d: retq                  # Return

0000000000400550 <mult2>:
  # a in %rdi, b in %rsi
  400550: mov %rdi,%rax      # a
  400553: imul %rsi,%rax     # a * b
  # s in %rax
  400557: retq               # Return
```

# Stack-based languages

- Languages that support recursion
  - e.g., C, Java, ...
  - Code must be "reentrant"
    - There is multiple simultaneous instantiations of a single procedure
  - Need some place to store state of each instantiation
    - Arguments
    - Local variables
    - Return pointer
- **Stack discipline**:
  - State for given procedure needed for limited time
    - From when called to when return
  - Callee returns before caller does
- Stack allocated in **Frames**:
  - Frame is state for single procedure instantiation

# Stack frames

- Contents:
  - Return information
  - Local storage (if needed)
  - Temporary space (if needed)
- Management:
  - Space allocated when enter procedure
    - "set-up" code
    - includes push by `call` instruction
  - Deallocated when return
    - "finish" code
    - includes pop by `ret` instruction
- Stack:

```
----------
 previous
 frame
----------
           <- frame pointer: %rbp (optional)
 `proc`
 frame
           <- stack pointer: %rsp
----------
```

# x86-64/Linux stack frame

- **Current stack frame**:
  - "Argument build": arguments for function about to call
  - Local variables: if can't keep in registers
  - Saved register context (preserve values that belong to caller)
  - Old frame pointer (optional)
- **Caller stack frame**:
  - Return address: pushed by `call` instruction
  - Arguments for current call
- Stack:

```
| ...             | \
|-----------------| |
| callee's arg 8  | |
|-----------------| | caller frame
| callee's arg 7  | |
|-----------------| |
| return addr     | /
|-----------------|
| old %rbp        | <- frame pointer %rbp (optional)
|-----------------|
| saved registers |
| + local vars    |
|-----------------|
| args build      |
| (optional)      | <- stack pointer %rsp
|-----------------|
```

## Example: `incr`

```c
long incr(long *p, long val)
{
    long x = *p;
    long y = x + val;
    *p = y;
    return x;
}
```

```s
# %rdi: argument p
# %rsi: argument val, y
# %rax: x, return value

incr:
  movq (%rdi), %rax   # x = *p
  addq %rax, %rsi     # val += x
  movq %rsi, (%rdi)   # *p = val
  ret
```

## Example: Calling `incr` #1

```c
long call_incr()
{
    long v1 = 15213; // <-
    long v2 = incr(&v1, 3000);
    return v1 + v2;
}
```

```s
call_incr:
  subq $16, %rsp        # | <-
  movq $15213, 8(%rsp)  # |
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr
  addq 8(%rsp), %rax
  addq $16, %rsp
  ret
```

- Initial stack frame:

```
| ...         |
| return addr | <- %rsp
```

- Resulting stack frame:

```
| ...         |
| return addr |
| 15213       | <- %rsp + 8
| (unused)    | <- %rsp
```

## Example: Calling `incr` #2

```c
long call_incr()
{
    long v1 = 15213;
    long v2 = incr(&v1, 3000); // <-
    return v1 + v2;
}
```

```s
call_incr:
  subq $16, %rsp
  movq $15213, 8(%rsp)
  movl $3000, %esi    # | <-
  leaq 8(%rsp), %rdi  # |
  call incr
  addq 8(%rsp), %rax
  addq $16, %rsp
  ret
```

- Stack structure:

```
| ...         |
| return addr |
| 15213       | <- %rsp + 8
| (unused)    | <- %rsp
```

- Registers:

```
%rdi: &v1
%rsi: 3000
```

## Example: Calling `incr` #3

```c
long call_incr()
{
    long v1 = 15213;
    long v2 = incr(&v1, 3000); // <-
    return v1 + v2;
}
```

```s
call_incr:
  subq $16, %rsp
  movq $15213, 8(%rsp)
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr # <-
  addq 8(%rsp), %rax
  addq $16, %rsp
  ret
```

- Stack structure:

```
| ...         |
| return addr |
| 18213       | <- %rsp + 8 (updated: 15213 -> 18213)
| (unused)    | <- %rsp
```

- Registers:

```
%rdi: &v1
%rsi: 3000
```

## Example: Calling `incr` #4

```c
long call_incr()
{
    long v1 = 15213;
    long v2 = incr(&v1, 3000);
    return v1 + v2; // <- (v1 + v2)
}
```

```s
call_incr:
  subq $16, %rsp
  movq $15213, 8(%rsp)
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr
  addq 8(%rsp), %rax  # | <-
  addq $16, %rsp      # |
  ret
```

- Stack structure:

```
| ...         |
| return addr |
| 18213       | <- %rsp + 8 (updated: 15213 -> 18213)
| (unused)    | <- %rsp
```

- Registers:

```
%rax: return value
```

- Updated stack structure:

```
| ...         |
| return addr | <- %rsp
```

## Example: Calling `incr` #5

```c
long call_incr()
{
    long v1 = 15213;
    long v2 = incr(&v1, 3000);
    return v1 + v2; // <- (return)
}
```

```s
call_incr:
  subq $16, %rsp
  movq $15213, 8(%rsp)
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr
  addq 8(%rsp), %rax
  addq $16, %rsp
  ret # <-
```

- Stack structure:

```
| ...         |
| return addr | <- %rsp
```

- Registers:

```
%rax: return value
```

- Final stack structure:

```
| ... | <- %rsp
```

# Register saving conventions

```s
yoo:
  ...
  movq $15213, %rdx
  call who
  addq %rdx, %rax
  ...
  ret

# reuse %rdx
who:
  ...
  subq $18213, %rdx
  ...
  ret
```

- Conventions:
  - **Caller saved**:
    - Caller saves temporary values in its frame before the call.
  - **Callee saved**:
    - Caller saves temporary values in its frame before using.
    - Callee restores them before returning to caller.

# x86-64 Linux register usage #1

- `%rax`
  - return value
  - caller-saved
  - can be modified by procedure
- `%rdi`, ..., `%r9`
  - arguments
  - caller-saved
  - can be modified by procedure
- `%r10`, `%r11`
  - temporaries
  - caller-saved
  - can be modified by procedure

# x86-64 Linux register usage #2

- `%rbx`, `%r12`, `%r13`, `%r14`
  - temporaries
  - callee-saved
  - callee must save & restore
- `%rbp`
  - callee-saved
  - callee must save & restore
  - may be used as frame pointer
- `%rsp`
  - special form of callee-saved
  - restored to original value upon exit from procedure

# Callee-saved example #1

```c
long call_incr2(long x)
{
    long v1 = 15213;
    long v2 = incr(&v1, 3000);
    return x + v2;
}
```

```s
call_incr2:
  pushq %rbx      # | <-
  subq $16, %rsp
  movq %rdi, %rbx
  movq $15213, 8(%rsp)
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr
  addq %rbx, %rax
  addq $16, %rsp
  popq %rbx
  ret
```

- Initial stack structure:

```
| ...         |
| return addr | <- %rsp
```

- Resulting stack structure:

```
| ...         |
| return addr |
| saved %rbx  | <- %rsp
```

# Callee-saved example #2

```s
call_incr2:
  pushq %rbx
  subq $16, %rsp
  movq %rdi, %rbx
  movq $15213, 8(%rsp)
  movl $3000, %esi
  leaq 8(%rsp), %rdi
  call incr
  addq %rbx, %rax
  addq $16, %rsp
  popq %rbx   # <-
  ret
```

- Stack structure:

```
| ...         |
| return addr |
| saved %rbx  | <- %rsp
```

- Pre-return stack structure:

```
| ...         |
| return addr | <- %rsp
```

# Recursive function

```c
long pcount_r(unsigned long x)
{
    if (x == 0)
        return 0;
    else
        return (x & 1) + pcount_r(x >> 1);
}
```

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx
  movq %rdi, %rbx
  andl $1, %ebx
  shrq %rdi
  call pcount_r
  addq %rbx, %rax
  popq %rbx
.L6:
  ret
```

## Terminal case

```c
// ...
if (x == 0)
  return 0;
// ...
```

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  # ...
.L6:
  ret
```

- Registers:

```
%rdi: argument x
%rax: return value
```

## Register save

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx  # <-
  movq %rdi, %rbx
  andl $1, %ebx
  shrq %rdi
  call pcount_r
  addq %rbx, %rax
  popq %rbx
.L6:
  ret
```

- Registers:

```
%rdi: argument x
```

- Stack:

```
| ...         |
| return addr |
| saved %rbx  | <- %rsp
```

## Call setup

```c
long pcount_r(unsigned long x)
{
    if (x == 0)
        return 0;
    else
        return (x & 1) + pcount_r(x >> 1); // <- (x & 1); (x >> 1)
}
```

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx
  movq %rdi, %rbx # |
  andl $1, %ebx   # | <-
  shrq %rdi       # |
  call pcount_r
  addq %rbx, %rax
  popq %rbx
.L6:
  ret
```

- Registers:

```
%rdi: x >> 1 (recursive argument)
%rbx: x & 1
```

## Call (recursive)

```c
long pcount_r(unsigned long x)
{
    if (x == 0)
        return 0;
    else
        return (x & 1) + pcount_r(x >> 1); // <- pcount_r(...)
}
```

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx
  movq %rdi, %rbx
  andl $1, %ebx
  shrq %rdi
  call pcount_r # <-
  addq %rbx, %rax
  popq %rbx
.L6:
  ret
```

- Registers:

```
%rbx: x & 1
%rax: recursive call return value
```

## Result

```c
long pcount_r(unsigned long x)
{
    if (x == 0)
        return 0;
    else
        return (x & 1) + pcount_r(x >> 1); // +
}
```

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx
  movq %rdi, %rbx
  andl $1, %ebx
  shrq %rdi
  call pcount_r
  addq %rbx, %rax # <-
  popq %rbx
.L6:
  ret
```

- Registers:

```
%rbx: x & 1
%rax: return value
```

## Completion

```s
pcount_r:
  movl $0, %eax
  testq %rdi, %rdi
  je .L6
  pushq %rbx
  movq %rdi, %rbx
  andl $1, %ebx
  shrq %rdi
  call pcount_r
  addq %rbx, %rax
  popq %rbx # <-
.L6:
  ret # <-
```

- Registers:

```
%rax: return value
```

- Stack:

```
| ... | <- %rsp
```

# Observation about recursion

- **Handled without special consideration**
  - Stack frames mean that each function call has private storage
    - Saved registers & local variables
    - Saved return pointer
  - Register saving conventions prevent 1 function call from corrupting another's data
    - Unless the C code explicitly does so (e.g., buffer overflow (later))
  - Stack discipline follows call / return pattern
    - If P calls Q, then Q returns before P
    - Last-In, First-Out
- **Also works for mutual recursion**
  - P calls Q, Q calls P

# x86-64 procedure summary

- Stack is the right data structure for procedure call / return
  - If P calls Q, then Q returns before P
- **Recursion (& mutual recursion) handled by normal calling convention**
  - Can safely store values in local stack frame and in callee-saved registers
  - Put function arguments at top of stack
  - Result return in `%rax`
- Pointers are addresses of values
  - On stack or global
