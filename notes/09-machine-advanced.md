# Memory layout

## x86-64 Linux memory layout

```
|-----------| 00007FFFFFFFFFFF
| Stack     | |
|-----------| | 8MB
|     ↓     | |
|...........|
|           |
|           |
|-----------|
| Shared    |
| Libraries |
|-----------|
|           |
|     ↑     |
|-----------|
| Heap      |
|-----------|
| Data      |
|-----------|
| Text      |
|-----------| 400000 <- hex address
|           |
|-----------| 000000
```

- Address range: ~2^47
- **Stack**
  - Runtime stack (8MB limit)
  - E.g., local variables
- **Heap**
  - Dynamically allocated as needed
  - When call `malloc()`, `calloc()`, `new()`
- **Data**
  - Statically allocated data
  - E.g., global vars, `static` vars, string constants
- **Text / Shared Libraries**
  - Executable machine instructions
  - Read-only

## Memory allocation example

```c
char big_array[1L<<24]; /* 16 MB */
char huge_array[1L<<31]; /* 2 GB */

int global = 0;

int useless() { return 0; }

int main ()
{
    void *p1, *p2, *p3, *p4;
    int local = 0;
    p1 = malloc(1L << 28); /* 256 MB */
    p2 = malloc(1L << 8); /* 256 B */
    p3 = malloc(1L << 32); /* 4 GB */
    p4 = malloc(1L << 8); /* 256 B */
}

/*
- local -> stack
- p1, p2, p3, p4 -> heap
- big_array, huge_array -> data
- main(), useless() -> text
*/
```

# Buffer overflow

## Recall: Memory referencing bug example

```c
typedef struct {
    int a[2];
    double d;
} struct_t;

double fun(int i) {
    volatile struct_t s;
    s.d = 3.14;
    s.a[i] = 1073741824; /* Possibly out of bounds */
    return s.d;
}
```

- Result is system specific

```
fun(0) ➙ 3.14
fun(1) ➙ 3.14
fun(2) ➙ 3.1399998664856
fun(3) ➙ 2.00000061035156
fun(4) ➙ 3.14
fun(6) ➙ Segmentation fault
```

- Explanation

```
| Critical State | 6
| ?              | 5
| ?              | 4
| d7 ... d4      | 3
| d3 ... d0      | 2
| a[1]           | 1
| a[0]           | 0
```

## Such problems are a big deal

- Generally called a "buffer overflow"
  - When exceeding the memory size allocated for an array
- Why a big deal
  - #1 technical cause of security vulnerabilities
    - _#1 overall cause is social engineering_
- Most common forms
  - Unchecked lengths on string inputs
  - Particularly for bounded character arrays on the stack
    - Sometimes referred to as stack smashing

## String library code

- Implementation of Unix function `gets()`
  - No way to specify limit on number of characters to read

```c
/* Get string from stdin */
char *gets(char *dest)
{
    int c = getchar();
    char *p = dest;
    while (c != EOF && c != '\n') {
        *p++ = c;
        c = getchar();
    }
    *p = '\0';
    return dest;
}
```

- Similar problems with other library functions
  - `strcpy`, `strcat`: Copy strings of arbitrary length
  - `scanf`, `fscanf`, `sscanf`, when given %s conversion specification

## Vulnerable buffer code

```c
/* Echo Line */
void echo()
{
    char buf[4]; /* Way too small! -> How big is enough? */
    gets(buf);
    puts(buf);
}

void call_echo() {
    echo();
}
```

- Demo

```bash
/bufdemo-nsp
# Type a string: 012345678901234567890123
# 012345678901234567890123

./bufdemo-nsp
# Type a string: 0123456789012345678901234
# Segmentation Fault
```

## Buffer overflow disassembly

```s
echo:
    4006cf: 48 83 ec 18     sub $0x18,%rsp
    4006d3: 48 89 e7        mov %rsp,%rdi
    4006d6: e8 a5 ff ff ff  callq 400680 <gets>
    4006db: 48 89 e7        mov %rsp,%rdi
    4006de: e8 3d fe ff ff  callq 400520 <puts@plt>
    4006e3: 48 83 c4 18     add $0x18,%rsp
    4006e7: c3              retq
    4006e8: 48 83 ec 08     sub $0x8,%rsp
    4006ec: b8 00 00 00 00  mov $0x0,%eax
    4006f1: e8 d9 ff ff ff  callq 4006cf <echo>
    4006f6: 48 83 c4 08     add $0x8,%rsp
    4006fa: c3              retq

call_echo:
    4006e8: 48 83 ec 08     sub $0x8,%rsp
    4006ec: b8 00 00 00 00  mov $0x0,%eax
    4006f1: e8 d9 ff ff ff  callq 4006cf <echo>
    4006f6: 48 83 c4 08     add $0x8,%rsp
    4006fa: c3              retq
```

## Buffer overflow stack

- Before call to `gets()`

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| Return Addr   |
| (8 bytes)     |
|---------------|
|               |
| 20 bytes      |
| unused        |
|               |
|---------------|
| 4 bytes       | buf   <- %rsp
|---------------|
```

```s
echo:
    subq $24, %rsp
    movq %rsp, %rdi
    call gets
    ...
```

## Buffer overflow stack example

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| 00 00 00 00   |
| 00 40 06 f6   |
|---------------|
|               |
| 20 bytes      |
| unused        |
|               |
|---------------|
| 4 bytes       | buf   <- %rsp
|---------------|
```

## Buffer overflow stack example #1

```bash
./bufdemo-nsp
# Type a string: 01234567890123456789012
# 01234567890123456789012
```

- After call to `gets()`

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| 00 00 00 00   |
| 00 40 06 f6   |
|---------------|
| 00 32 31 30   |
| 39 38 37 36   |
| 35 34 33 32   |
| 31 30 39 38   |
| 37 36 35 34   |
|---------------|
| 33 32 31 30   | buf   <- %rsp
|---------------|
```

- Overflowed buffer, but did not corrupt state

## Buffer overflow stack example #2

```bash
./bufdemo-nsp
# Type a string: 0123456789012345678901234
# Segmentation Fault
```

- After call to `gets()`

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| 00 00 00 00   |
| 00 40 00 34   | (corrupted)
|---------------|
| 33 32 31 30   |
| 39 38 37 36   |
| 35 34 33 32   |
| 31 30 39 38   |
| 37 36 35 34   |
|---------------|
| 33 32 31 30   | buf   <- %rsp
|---------------|
```

- Overflowed buffer and corrupted return pointer

## Buffer overflow stack example #3

```bash
./bufdemo-nsp
# Type a string: 012345678901234567890123
# 012345678901234567890123
```

- After call to `gets()`

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| 00 00 00 00   |
| 00 40 06 00   | (corrupted)
|---------------|
| 33 32 31 30   |
| 39 38 37 36   |
| 35 34 33 32   |
| 31 30 39 38   |
| 37 36 35 34   |
|---------------|
| 33 32 31 30   | buf   <- %rsp
|---------------|
```

- Overflowed buffer, corrupted return pointer, but program **seems** to work
- Explain:
  - "Returns" to unrelated code
  - Lots of things happen, without modifying critical state
  - Eventually executes `retq` back to main

```s
register_tm_clones:
    ...
    400600: mov %rsp,%rbp
    400603: mov %rax,%rdx
    400606: shr $0x3f,%rdx
    40060a: add %rdx,%rax
    40060d: sar %rax
    400610: jne 400614
    400612: pop %rbp
    400613: ret
```

## Code injection attacks

```c
void P() {
    Q();
    ... // return address A
}

int Q() {
    char buf[64];
    gets(buf);
    ...
    return ...;
}
```

- Stack after call to `gets()`

```
|-----------|
|           | |
|           | | P stack frame
|-----------| |
| B         | | (overwrite return address A)
|-----------|
| pad       | |
|           | |
|-----------| | Q stack frame
| exploit   | |
| code      | | <- address of buffer B
|-----------|
```

- Mechanism:
  - Input string contains byte representation of executable code
  - Overwrite return address A with address of buffer B
  - Will jump to exploit code when Q executes `ret`

## Exploits based on buffer overflow

- Buffer overflow can allow remote machines to execute arbitrary code on victim machines
- Common in real programs
  - Recent measures make these attacks much more difficult
- Example across decades
  - Original "Internet worm" (1988)
  - "IM wars" (1999)
  - Twilight hack on Wii (2000s)
  - ...

## Aside: Worms & Viruses

- Worm: a program that
  - can run by itself
  - can propagate a fully working version of itself to other computers
- Virus: code that
  - adds itself to other programs
  - does not run independently
- Both are (usually) designed to spread among computers and to wreak havoc

## What to do about buffer overflow attacks

- Avoid overflow vulnerabilities
- Employ system-level protections
- Have compiler use "stack canaries"

## 1. Avoid overflow vulnerabilities in code

```c
/* Echo Line */
void echo()
{
  char buf[4]; /* Way too small! */
  fgets(buf, 4, stdin);
  puts(buf);
}
```

- For example, use library routines that limit string lengths
  - `fgets` instead of `gets`
  - `strncpy` instead of `strcpy`
  - Don't use `scanf` with `%s` conversion specification
    - Use `fgets` to read the string
    - Or use `%ns` where n is a suitable integer

## 2. System-level protections can help

- **Randomized stack offsets**
  - At start of program, allocate random amount of space on stack
  - Shifts stack address for entire program
  - Makes it difficult for hacker to predict beginning of inserted code

```
|-----------|
|           | |
|           | | P stack frame
|-----------| |
| B?        | | (B is different each time since stack is shifted)
|-----------|
| pad       | |
|           | |
|-----------| | Q stack frame
| exploit   | |
| code      | | <- B
|-----------|
```

- **Non-executable segments**:
  - In traditional x86, can mark region of memory as either "read-only" or "writable" (can execute anything readable)
  - x86-64 added explicit "execute" permission
  - Stack marked as non-executable

```
|-----------|
|           | |
|           | | P stack frame
|-----------| |
| B         | |
|-----------|
| pad       | |
|           | |
|-----------| | Q stack frame
| exploit   | |
| code      | | <- B (any attempt to execute this code will fail)
|-----------|
```

## 3. Stack canaries can help

- Idea
  - Place special value ("canary") on stack just beyond buffer
  - Check for corruption before exiting function
- GCC implementation:
  - `fstack-protector`
  - Now the default

```bash
./bufdemo-sp
# Type a string:0123456
# 0123456

./bufdemo-sp
# Type a string:01234567
# *** stack smashing detected ***
```

### Protected buffer disassembly

```c
/* Echo Line */
void echo()
{
  char buf[4]; /* Way too small! */
  gets(buf);
  puts(buf);
}
```

```s
echo:
  40072f: sub $0x18,%rsp
  400733: mov %fs:0x28,%rax #
  40073c: mov %rax,0x8(%rsp) #
  400741: xor %eax,%eax
  400743: mov %rsp,%rdi
  400746: callq 4006e0 <gets>
  40074b: mov %rsp,%rdi
  40074e: callq 400570 <puts@plt>
  400753: mov 0x8(%rsp),%rax #
  400758: xor %fs:0x28,%rax #
  400761: je 400768 <echo+0x39>
  400763: callq 400580 <__stack_chk_fail@plt> #
  400768: add $0x18,%rsp
  40076c: retq
```

### Setting up canaries

- Before call to `gets`

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| Return Addr   |
| (8 bytes)     |
|---------------|
|               |
|---------------|
| Canary        |
| (8 bytes)     |
|---------------|
|               |
|---------------|
| 4 bytes       | buf   <- %rsp
|---------------|
```

```s
echo:
  ...
  movq %fs:40, %rax # Get canary (value initialized randomly)
  movq %rax, 8(%rsp) # Place on stack
  xorl %eax, %eax # Erase canary from %rax
```

### Checking canaries

- After call to `gets` (Input: 0123456)

```
|---------------|
| Stack frame   |
| for call_echo |
|---------------|
| Return Addr   |
| (8 bytes)     |
|---------------|
|               |
|---------------|
| Canary        |
| (8 bytes)     |
|---------------|
| 00 36 35 34   |
|---------------|
| 33 32 31 30   | buf   <- %rsp
```

```s
echo:
  ...
  movq 8(%rsp), %rax # Retrieve from stack
  xorq %fs:40, %rax # Compare to canary
  je .L6 # If same, OK
  call __stack_chk_fail # FAIL
.L6:
  ...
```

## Return-oriented programming attacks

- Challenge for hackers
  - Stack randomization makes it hard to predict buffer location
  - Marking stack non-executable makes it hard to insert binary code
- Alternative strategy
  - Use existing code (e.g., library code from stdlib)
  - String together fragments to achieve overall desired outcome
  - Does not overcome stack canaries
- Construct program from gadgets
  - **Gadget**: Sequence of instruction ending in `ret` (encoded by single byte `0xc3`)
  - Code positions fixed from run to run
  - Code is executable

### Gadget example #1

```c
long ab_plus_c(long a, long b, long c)
{
  return a*b + c;
}
```

```s
00000000004004d0 <ab_plus_c>:
  4004d0:   48 0f af fe     imul %rsi,%rdi
  4004d4: | 48 8d 04 17 |   lea (%rdi,%rdx,1),%rax
  4004d8: | c3          |   retq
```

- Use tail end of existing function:
  - `rax <- rdi + rdx`
  - Gadget address = `0x4004d4`

### Gadget example #2

```c
void setval(unsigned *p) {
  *p = 3347663060u;
}
```

```s
<setval>:
  4004d9:   c7 07 d4 | 48 89 c7 |   movl $0xc78948d4,(%rdi)
  4004df: | c3 |                    retq
```

- Repurpose byte codes:
  - `48 89 c7` encodes `movq %rax %rdi` <-> `rdi <- rax`
  - Gadget address = `0x4004dc`

### ROP execution

- Stack:

```
        |----------|
        |(address) | -> [ gadget n code | c3 ]
        |----------|
        | ...      |
        |----------|
        |(address) | -> [ gadget 2 code | c3 ]
        |----------|
        |(address) | -> [ gadget 1 code | c3 ]
%rsp->  |----------|
```

- Buffer overflow allows writing addresses of gadgets
- Trigger with `ret` instruction: will start executing Gadget 1
- Final `ret` in each gadget will start next one

# Unions

## Union allocation

- Allocate according to largest element
- Can only use 1 field at a time

```c
union U1 {
  char c;
  int i[2];
  double v;
} *up;

struct S1 {
  char c;
  int i[2];
  double v;
} *sp;
```

```
  | c |
  | i[0] | i[1] |
  |      v      |
up+0   up+4   up+8


  | c | 3 bytes | i[0] | i[1] | 4 bytes |     v      |
sp+0          sp+4   sp+8             sp+16        sp+24
```

## Using union to access bit patterns

```c
typedef union {
  float f;
  unsigned u;
} bit_float_t;
```

```
| u   |
| f   |
0     4
```

```c
float bit2float(unsigned u)
{
  bit_float_t arg;
  arg.u = u;
  return arg.f;
}

unsigned float2bit(float f)
{
  bit_float_t arg;
  arg.f = f;
  return arg.u;
}
```

# Byte ordering revisited

- Idea
  - short/long/quad words stored in memory as 2/4/8 consecutive bytes
  - Which byte is most/least significant?
  - Can cause problem when exchanging data between machines
- Big Endian
  - Most significant byte has lowest address
  - Architecture: Sparc
- Little Endian
  - Least significant byte has lowest address
  - Architecture: Intel x86, ARM Android/iOS
- Bi Endian
  - Can be configured either way
  - Architecture: ARM

# Summary of compound types in C

- Arrays
  - Contiguous allocation of memory 
  - Aligned to satisfy every element's alignment requirement
  - Pointer to 1st element
  - No bounds checking 
- Structures
  - Allocate bytes in order declared
  - Pad to satisfy alignment 
- Unions
  - Overlay declarations
  - Way to circumvent type system
