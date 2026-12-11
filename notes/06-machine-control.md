# Processor state (x86-64)

- Registers store information about currently executing program
  - temporary data: %rax, ...
  - current stack top: %rsp
  - current instruction: %rip
  - status of recent tests (condition codes): CF, ZF, SF, OF

# Condition codes

## Single-bit registers

- CF: carry flag (for unsigned)
- SF: sign flag (for signed)
- ZF: zero flag
- OF: overflow flag (for signed)

## Setting condition codes

- **Not set by `leaq` instruction**

- **Implicitly set by arithmetic operations** (think of it as side effect):

```
Example: addq Src,Dest <-> t = a + b

. CF set if carry out from MSB (unsigned overflow)
. ZF set if t == 0
. SF set if t < 0 (as signed)
. OF set if signed overflow: (a > 0 && b > 0 && t < 0) || (a < 0 && b < 0 && t >= 0)
```

- **Explicitly set by compare instruction**:

```
cmpq Src2,Src1
. cmpq b,a is like computing a-b without setting destination

. CF set if unsigned borrow occurred
  . a - b = a + (~b) + 1
  . x86 inverts carry out to represent borrow: CF = ~carry_out
    . CF = 1 when carry_out == 0 (unsigned a < b, borrow needed)
    . CF = 0 when carry_out == 1 (unsigned a >= b, no borrow)
. ZF set if a == b
. SF set if (a - b) < 0 (as signed)
. OF set if signed overflow: (a > 0 && b < 0 && (a - b) < 0) || (a < 0 && b > 0 && (a - b) > 0)
  . a == b -> a - b is always 0 (never overflow signed arithmetic)
```

- **Explicitly set by test instruction**:

```
testq Src2, Src1
. testq b,a is like computing a&b without setting destination
. useful to have one of the operands be a mask: used to inspect specific bits within a register.

. ZF set when a&b == 0
. SF set when a&b < 0 (as signed)

. bitwise logic doesn't involve "carrying" or "overflowing" -> CF and OF flags are irrelevant and cleared by the hardware.
```

## Reading condition codes

- **setX instructions**:
  - set lowest-order byte of destination to 0 or 1 based on combinations of condition codes.
  - does not alter remaining 7 bytes.

```
setX        Condition           Description
---------------------------------------------------
sete        ZF                  Equal / Zero
setne       ~ZF                 Not Equal / Not Zero
sets        SF                  Negative
setns       ~SF                 Nonnegative
setg        ~(SF ^ OF) & ~ZF    Greater (signed)
setge       ~(SF ^ OF)          Greater or Equal (signed)
setl        (SF ^ OF)           Less (signed)
setle       (SF ^ OF) | ZF      Less or Equal (signed)
seta        ~CF & ~ZF           Above (unsigned)
setb        CF                  Below (unsigned)
```

- **Typically combined with** `movzbl` instruction:
  - Name: Move with Zero-Extend Byte to Long (32 bit).
  - Purpose: Zero out the upper 7 bytes of the register, so the result is just 0 or 1.
  - **Note:** In x86-64, any instruction that writes to a 32-bit register (like `%eax`) automatically zeros out the upper 32 bits of the corresponding 64-bit register (like `%rax`).

```c
int gt (long x, long y)
{
    return x > y; // return 0 or 1
}
```

```s
# %rdi: Argument x
# %rsi: Argument y
# %rax: Return value

cmpq %rsi, %rdi     # Compare x and y
setg %al            # Set when >
movzbl %al, %eax    # Zero upper 7 bytes of %rax
ret
```

- **Reference lowest-order byte**:

```
%rax: %al
%rbx: %bl
%rcx: %cl
%rdx: %dl
%rsi: %sil
%rdi: %dil
%rsp: %spl
%rbp: %bpl
%r8: %r8b   (%r8 -> %r15: similar)
```

- **Explain condition & description**:

```
- Consider condition codes after performing a - b

setl                (SF ^ OF)           Less (signed)
. Case 1: OF = 0 (no overflow)
  SF = 1 (negative) -> a < b
. Case 2: OF = 1 (overflow)
  SF = 0 -> the result "looks" positive but has been wrapped around (negative overflow) -> a - b < 0 mathematically -> a < b

setle               (SF ^ OF) | ZF      Less or Equal (signed)
. similar to 'less', plus check if a - b == 0

setg                ~(SF ^ OF) & ~ZF    Greater (signed)
. opposite logic of "less or equal"
. ~(SF ^ OF): "not less than"
. ~ZF: "not equal to"

setge               ~(SF ^ OF)          Greater or Equal (signed)
. opposite logic of "less"

setb                CF                  Below (unsigned)
seta                ~CF & ~ZF           Above (unsigned)
. Mathematically: unsigned subtraction require borrowing if a < b
  . a - b = a - b if a >= b
  . a - b = (2^w + a) - b if a < b
. CF = 1 if need borrowing, CF = 0 otherwise
```

# Conditional branches

## Jumping

- **jX instructions**: jump to different part of code depending on conditional codes

```
jX        Condition           Description
---------------------------------------------------
jmp       1                   Unconditional

{je, jne, js, jns, jg, jge, jl, jle, ja, jb}: similar conditions as setX
```

## Conditional branch example

- Old style:

```c
// control.c
long absdiff(long x, long y)
{
    long result;
    if (x > y)
	    result = x-y;
    else
	    result = y-x;
    return result;
}
```

```s
# compile: gcc -Og -S control.c

# %rdi: argument x
# %rsi: argument y
# %rax: return value

absdiff:
	cmpq	%rsi, %rdi
	jle	.L4
	movq	%rdi, %rax # res = x
	subq	%rsi, %rax # res = res - y
	ret
.L4:    # x <= y
	movq	%rsi, %rax # res = y
	subq	%rdi, %rax # res = res - x
	ret
```

- With `goto`:

```c
// control.c
long absdiff_j(long x, long y)
{
    long result;
    int ntest = x <= y;
    if (ntest)
        goto Else;
    result = x - y;
    goto Done;
Else:
    result = y - x;
Done:
    return result;
}
```

```s
absdiff_j:
	cmpq	%rsi, %rdi
	jg	.L7
	movq	%rsi, %rax # res = y
	subq	%rdi, %rax # res = res - x
	ret
.L7:    # x > y
	movq	%rdi, %rax # res = x
	subq	%rsi, %rax # res = res - y
.L8:
	ret
```

- With condition expression:

```c
long absdiff_cond(long x, long y)
{
    return x > y ? x - y : y - x;
}
// Assembly: same as "old-style" (just different labels)
```

- Try to generate conditional move:

```c
long absdiff_cm(long x, long y)
{
    long result;
    result = x - y;
    long eval = y - x;
    if (x <= y)
        result = eval;
    return result;
}
```

```s
# without conditional move

absdiff_cm:
	movq	%rdi, %rdx # temp = x
	subq	%rsi, %rdx # temp = temp - y
	movq	%rsi, %rax # res = y
	subq	%rdi, %rax # res = y - x
	cmpq	%rsi, %rdi
	jle	.L9
	movq	%rdx, %rax # res = temp
.L9: # x <= y
	ret
```

```s
# with conditional move
# compile with -O1 instead of -Og

absdiff_cm:
	movq	%rdi, %rdx # temp = x
	subq	%rsi, %rdx # temp = temp - y
	movq	%rsi, %rax # res = y
	subq	%rdi, %rax # res = res - x
	cmpq	%rsi, %rdi
	cmovg	%rdx, %rax # res = temp if x > y
	ret
```

## Using conditional moves

- Instruction support: `if (Test) Dest <- Src`
- GCC tries to use them, but only when known to be **safe**
- **Why use conditional move:**
  - avoid branch mis-prediction penalty
  - do not require control transfer
- **Bad cases:** (since both values get computed)
  - expensive computation: `val = test(x) ? hard1(x) : hard2(x);`
  - risky computation: `val = p ? *p : 0;` (dereference NULL pointer)
  - computation has side effect: `val = x > 0 ? x *= 7 : x += 3;`

# Loops

## `do-while`

- Example:

```c
// C code
// pop count: count number of 1's in x
long pcount_do(unsigned long x)
{
    long result = 0;
    do
    {
        result += x & 0x1;
        x >>= 1;
    } while (x);
    return result;
}

// Goto version
long pcount_goto(unsigned long x)
{
    long result = 0;
loop:
    result += x & 0x1;
    x >>= 1;
    if (x) goto loop;
    return result;
}
```

- Compilation:

```s
# compile: gcc -Og -S loop.c

# %rdi: argument x
# %rax: result

pcount_goto:
	movl	$0, %edx    # temp = 0
.L4: # loop:
	movq	%rdi, %rax  # result = x
	andl	$1, %eax    # result = x & 1
	addq	%rdx, %rax  # result += temp
	movq	%rax, %rdx  # temp = result
	shrq	%rdi        # x >>= 1
	jne	.L4           # if (x) goto loop
	ret
```

- General `do-while` translation:

```c
// C code
do
  Body
while (Test);

// Goto version
loop:
  Body
  if (Test)
    goto loop;

Body:
{
  statement_1;
  statement_2;
  ...
}
```

## `while`

- Example 1:

```c
// C code
long pcount_while(unsigned long x)
{
    long result = 0;
    while (x)
    {
        result += x & 0x1;
        x >>= 1;
    }
    return result;
}

// Goto - jump to middle
// - initial goto starts loop at test
long pcount_goto_jtm(unsigned long x)
{
    long result = 0;
    goto test;
loop:
    result += x & 0x1;
    x >>= 1;
test:
    if (x) goto loop;
    return result;
}
```

- General `while` translation 1:
  - "jump to middle" translation
  - used with `-Og`

```c
while (Test)
  Body

// Goto version
  goto test;
loop:
  Body
test:
  if (Test)
    goto loop;
done:
```

- Example 2:

```c
// C code: same as example 1

// Goto - do-while version
// - initial condition guards entrance to loop
long pcount_goto_dw(unsigned long x)
{
    long result = 0;
    if (!x) goto done;
loop:
    result += x & 0x1;
    x >>= 1;
    if (x) goto loop;
done:
    return result;
}
```

- General `while` translation 1:
  - "do-while" conversion
  - used with `-O1`

```c
while (Test)
  Body

// do-while version
if (!Test)
  goto done;
do
  Body
while (Test);

// goto version
  if (!Test)
    goto done;
loop:
  Body
  if (Test)
    goto loop;
done:
```

## `for`

- General form:

```c
for (Init; Test; Update)
  Body
```

- Example:

```c
#define WSIZE 8 * sizeof(int) // bit width of an int

long pcount_for(unsigned long x)
{
    size_t i;
    long result = 0;
    for (i = 0; i < WSIZE; i++)
    {
        unsigned bit = (x >> i) & 0x1;
        result += bit;
    }
    return result;
}
```

- `for` loop -> `while` loop:

```c
for (Init; Test; Update)
  Body

// while version
Init;
while (Test) {
  Body
  Update;
}
```

- `for-while` conversion

```c
long pcount_for_while(unsigned long x)
{
    size_t i;
    long result = 0;
    i = 0;
    while (i < WSIZE)
    {
        unsigned bit = (x >> i) & 0x1;
        result += bit;
        i++;
    }
    return result;
}
```

- `for--do-while` conversion:

```c
// Goto version
long pcount_for_goto_dw(unsigned long x)
{
    size_t i;
    long result = 0;
    i = 0;            // Init
    if (!(i < WSIZE)) // !Test
        goto done;
loop:
    { // Body
        unsigned bit = (x >> i) & 0x1;
        result += bit;
    }
    i++;           // Update
    if (i < WSIZE) // Test
        goto loop;
done:
    return result;
}

// Initial test can be optimized away
// (i starts at 0 and WSIZE is always > 0)
long pcount_for_goto_dw(unsigned long x)
{
    size_t i;
    long result = 0;
    i = 0;            // Init
loop:
    { // Body
        unsigned bit = (x >> i) & 0x1;
        result += bit;
    }
    i++;           // Update
    if (i < WSIZE) // Test
        goto loop;
done:
    return result;
}
```

# Switch statement

## Example

```c
long switch_eg(long x, long y, long z)
{
    long w = 1;
    switch (x)
    {
    case 1:
        w = y * z;
        break;
    case 2:
        w = y / z;
        /* Fall Through */
    case 3:
        w += z;
        break;
    case 5:
    case 6:
        w -= z;
        break;
    default:
        w = 2;
    }
    return w;
}

// multiple case labels: 5, 6
// fall through cases: 2
// missing cases: 4
```

## Jump table structure

- `switch` form:

```c
switch (x) {
  case val_0:
    Block 0
  case val_1:
    Block 1
    ...
  case val_n-1:
    Block n-1
}
```

- Translation (extended C):

```c
goto *JTab[x];
```

- **Jump table**: Let a compiler implement a `switch` statement in O(1) time (a single memory lookup and indirect jump)

```
jtab: | Targ0   |
      | Targ1   |
      | ...     |
```

- **Jump targets**:

```
Targ0:  | Code block 0 |
Targ1:  | Code block 1 |
...
```

## Assembly (of example)

```s
# Register usage:
# %rdi: arg x
# %rsi: arg y
# %rdx: arg z
# %rax: return value
#
# (note that w is not initialized here)

# Jump table
.section .rodata
  .align 8
.L4:
  .quad .L8 # x = 0 (default case)
  .quad .L3 # x = 1
  .quad .L5 # x = 2
  .quad .L9 # x = 3
  .quad .L8 # x = 4 (default case)
  .quad .L7 # x = 5
  .quad .L7 # x = 6

switch_eg:
  movq  %rdx, %rcx      # move z to %rcx
  cmpq  $6, %rdi        # x vs. 6
  ja    .L8             # (x > 6) use default
  jmp   *.L4(,%rdi,8)   # indirect jump: goto *JTab[x]
```

## Assembly setup explanation:

- Table structure:
  - Each target requires 8 bytes
  - Base address at `.L4`
- Jumping:
  - Direct: `jmp .L8`
    - Jump target is denoted by label `.L8`
  - Indirect: `jmp *.L4(,%rdi,8)`
    - Start of jump table: `.L4`
    - Must scale by factor of 8 (addresses are 8 bytes)
    - Fetch target from effective address `.L4 + x*8`
    - Only for `0 <= x <= 6`

## Code Blocks (x == 1)

```s
.L3:
  movq %rsi, %rax # w = y
  imulq %rdx, %rax # w = y*z
  ret
```

## Code Blocks (x == 2, x == 3)

- Handling fall-through:

```c
case 2:
  w = y / z;
case 3:
  w += z;
  break;

// === equivalent ===

case 2:
  w = y / z;
  goto merge;

case 3:
  w = 1;
merge:
  w += z;
```

- Assembly:

```s
.L5: # Case 2
  movq %rsi, %rax # w = y
  cqto # (Convert Quadword to Octaword) sign-extends the 64-bit dividend in %rax into the 128-bit pair %rdx:%rax before a 64-bit signed division (idivq)
  idivq %rcx # w = y/z
  jmp .L6 # goto merge
.L9: # Case 3
  movl $1, %eax # w = 1
.L6: # merge:
  addq %rcx, %rax # w += z
  ret
```

## Code blocks (x == 5, x == 6, default)

```s
.L7: # Case 5,6
  movl $1, %eax # w = 1
  subq %rdx, %rax # w -= z
  ret
.L8: # Default:
  movl $2, %eax # w = 2
  ret
```

# Summary

- C control:
  - `if-else`
  - `do-while`, `while`, `for`
  - `switch`
- Assembly control:
  - conditional jump
  - conditional move
  - indirect jump (via jump tables)
- Standard techniques:
  - loops converted to do-while or jump-to-middle form.
  - large switch statements use jump tables.
  - sparse switch statements may use decision trees (if-else).
