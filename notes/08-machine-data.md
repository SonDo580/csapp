# Array

## Array allocation

- Basic principle:
  - `T A[L];`
  - Array of type T and length L
  - Contiguously allocated region of `L * sizeof(T)` bytes in memory
  - Identifier A can be used as a pointer to array element 0: type `T*`

## Array example

```c
#define ZLEN 5
typedef int zip_dig[ZLEN];
zip_dig cmu = { 1, 5, 2, 1, 3 };
zip_dig mit = { 0, 2, 1, 3, 9 };
zip_dig ucb = { 9, 4, 7, 2, 0 };

// zip_dig cmu <-> int cmu[5]
```

## Array accessing example

```c
int get_digit(zip_dig z, int digit)
{
    return z[digit];
}
```

```s
# %rdi = z
# %rsi = digit

movl (%rdi,%rsi,4), %eax # z[digit]
```

- `%rdi` contains starting address of array
- `%rsi` contains array index
- Desired digit at `%rdi + 4 * %rsi`
- Use memory reference `(%rdi,%rsi,4)`

## Array loop example

```c
void zincr(zip_dig z) {
    size_t i;
    for (i = 0; i < ZLEN; i++)
        z[i]++;
}
```

```s
# %rdi = z
    movl $0, %eax # i = 0
    jmp .L3 # goto middle
.L4: # loop:
    addl $1, (%rdi,%rax,4) # z[i]++
    addq $1, %rax # i++
.L3: # middle
    cmpq $4, %rax # i:4
    jbe .L4 # if <=, goto loop
    ret
```

## Multidimensional (nested) array

- Declaration: `T A[R][C]`
  - 2D array of data type T
  - R rows, C columns
  - Type T element requires K bytes
- Array size: `R * C * K` bytes
- Arrangement: **Row-Major Ordering**

```
| A[0][0]   ... A[0][C-1]   |
|           ...             |
| A[R-1][0] ... A[R-1][C-1] |

-> In memory:

| A[0][0] | ... | A[0][C-1] | A[1][0] | ... | A[1][C-1] | ...
<----------------------- K*R*C bytes ----------------------->
```

## Nested array example

```c
#define PCOUNT 4
zip_dig pgh[PCOUNT] =
 {{1, 5, 2, 0, 6},
 {1, 5, 2, 1, 3 },
 {1, 5, 2, 1, 7 },
 {1, 5, 2, 2, 1 }};

```

- `zip_dig pgh[4]` <-> `int pgh[4][5]`
  - `pgh`: array of 4 elements, allocated contiguously
  - Each element is an array of 5 `int`'s, allocated contiguously

## Nested array row access

- **Row vectors**:
  - `A[i]` is array of C elements
  - Starting address `A + i*(C*K)`

## Nested array row access code

```c
int *get_pgh_zip(int index)
{
    return pgh[index];
}
```

```s
# %rdi = index

leaq (%rdi,%rdi,4),%rax # 5*index     (index + 4*index)
leaq pgh(,%rax,4),%rax # pgh + 20*index     (pgh + 4*5*index)
```

## Nested array element access

- Array elements:
  - `A[i][j]` is element of type T, which requires K bytes
  - Address: `A + i*(C*K) + j*K` = `A + (i*C + j)*K`

## Nested array element access code

```c
int get_pgh_digit(int index, int dig)
{
    return pgh[index][dig];
}
```

```s
leaq (%rdi,%rdi,4), %rax # 5*index  (index + 4*index)
addl %rax, %rsi # 5*index + dig
movl pgh(,%rsi,4), %eax # M[pgh + 4*(5*index + dig)]
```

## Multi-level array example

```c
zip_dig cmu = { 1, 5, 2, 1, 3 };
zip_dig mit = { 0, 2, 1, 3, 9 };
zip_dig ucb = { 9, 4, 7, 2, 0 };

#define UCOUNT 3
int *univ[UCOUNT] = {mit, cmu, ucb};
```

- Variable `univ` denotes array of 3 elements
- Each element is a pointer (8 bytes)
- Each pointer points to array of `int`'s

## Element access in multi-level array

```c
int get_univ_digit(size_t index, size_t digit)
{
    return univ[index][digit];
}
```

```s
salq $2, %rsi # 4*digit
addq univ(,%rdi,8), %rsi # p = univ[index] + 4*digit
movl (%rsi), %eax # return *p
ret
```

- Computation:
  - Element access: `Mem[Mem[univ + 8*index] + 4*digit]`
  - Must do 2 memory reads:
    - First get pointer to row array
    - Then access element within array

## Array element access

- Accesses looks similar in C, but address computations are very different

```c
// Nested array
// Mem[pgh + 20*index + 4*digit]
int get_pgh_digit(size_t index, size_t digit)
{
    return pgh[index][digit];
}

// Multi-level array
// Mem[Mem[univ + 8*index] + 4*digit]
int get_univ_digit(size_t index, size_t digit)
{
    return univ[index][digit];
}
```

## N x N matrix code

- Fixed dimensions: know value of N at compile time

```c
#define N 16
typedef int fix_matrix[N][N];

/* Get element a[i][j] */
int fix_ele(fix_matrix a, size_t i, size_t j)
{
    return a[i][j];
}
```

- Variable dimensions, explicit indexing

```c
#define IDX(n, i, j) ((i)*(n)+(j))

/* Get element a[i][j] */
int vec_ele(size_t n, int *a, size_t i, size_t j)
{
    return a[IDX(n,i,j)];
}
```

- Variable dimensions, implicit indexing

```c
/* Get element a[i][j] */
int var_ele(size_t n, int a[n][n], size_t i, size_t j)
{
    return a[i][j];
}
```

## 16 x 16 matrix access

- Array elements:
  - Address: `A + i*(C*K) + j*K`
  - C = 16, K = 4 -> `C*K = 64`

```c
/* Get element a[i][j] */
int fix_ele(fix_matrix a, size_t i, size_t j) {
    return a[i][j];
}
```

```s
# a in %rdi, i in %rsi, j in %rdx

salq $6, %rsi # 64*i
addq %rsi, %rdi # a + 64*i
movl (%rdi,%rdx,4), %eax # M[a + 64*i + 4*j]
ret
```

## n x n matrix access

- Array elements:
  - Address: `A + i*(C*K) + j*K`
  - C = n, K = 4
  - Must perform integer multiplication

```c
/* Get element a[i][j] */
int var_ele(size_t n, int a[n][n], size_t i, size_t j)
{
    return a[i][j];
}
```

```s
# n in %rdi, a in %rsi, i in %rdx, j in %rcx

imulq %rdx, %rdi # n*i
leaq (%rsi,%rdi,4), %rax # a + 4*n*i
movl (%rax,%rcx,4), %eax # a + 4*n*i + 4*j
ret
```

# Structure

## Structure representation

```c
struct rec {
    int a[4];
    size_t i;
    struct rec *next;
};
```

```
| a         |   i   | next  |
0           16      24      32
```

- Structure represented as block of memory
  - Big enough to hold all of the fields
- Fields ordered according to declaration
  - Even if another ordering could yield a more compact representation
- Compiler determines overall size + positions of fields
  - Machine level program has no understanding of the structures in the source code.

## Generating pointer to structure member

- Offset of each structure member determined at compile time
- Generating pointer to array element:

```c
int *get_ap(struct rec *r, size_t idx)
{
    return &r->a[idx];
}
```

```s
# r in %rdi, idx in %rsi

leaq (%rdi,%rsi,4), %rax    # r + 4*idx
ret
```

## Following linked list

```c
void set_val(struct rec *r, int val)
{
    while (r) {
        int i = r->i;
        r->a[i] = val;
        r = r->next;
    }
}
```

```s
# r in %rdi, val in %rsi

.L11: # loop:
    movslq 16(%rdi), %rax # i = M[r+16]
    movl %esi, (%rdi,%rax,4) # M[r+4*i] = val
    movq 24(%rdi), %rdi # r = M[r+24]
    testq %rdi, %rdi # Test r
    jne .L11 # if !=0 goto loop
```

## Structures & Alignment

```c
truct S1 {
    char c;
    int i[2];
    double v;
} *p;
```

- Unaligned data

```
| c  | i[0] | i[1] |    v       |
p   p+1    p+5    p+9          p+17
```

- Aligned data
  - Primitive data type requires K bytes
  - Address must be multiple of K
  - Structure has alignment requirement K = largest alignment of element

```
| c | 3B | i[0]  | i[1]  | 4B |    v       |
p        p+4    p+8          p+16         p+24
^        ^      ^            ^            ^
of 8     of 4   of 4         of 8         of 8
```

## Alignment principles

- Aligned data
  - Primitive data type requires K bytes
  - Address must be multiple of K
  - Required on some machine, advises on x86-64
- Motivation
  - Memory accessed by (aligned) chunk of 4 or 8 bytes (system dependent)
    - Inefficient to load or store datum that spans quad word boundaries (8 bytes)
    - Virtual memory is trickier when datum spans 2 pages
- Compiler
  - Inserts gaps in structure to ensure correct alignment of fields

## Special cases of alignment (x86-64)

- 1 byte: `char`
  - no restrictions on address
- 2 bytes: `short`
  - lowest 1 bit of address must be 0
- 4 bytes: `int`, `float`
  - lowest 2 bits of address must be 00
- 8 bytes: `double`, `long`, `char *`
  - lowest 3 bits of address must be 000
- 16 bytes: `long double`
  - lowest 4 bits of address must be 0000

## Satisfying alignment with structures

- Within structure
  - Must satisfy each element's alignment requirement
- Overall structure placement
  - Each structure has alignment requirement K, where K = largest alignment of any element
  - Initial address & structure length must be multiples of K

## Array of structures

- Satisfy alignment requirement for every element
  -> initial address & length of the array are also multiples of K

## Accessing array elements

```c
struct S3 {
    short i;
    float v;
    short j;
} a[10];
```

- Compute array offset: `12 * idx`
  - 12 is `sizeof(S3)`, which includes alignment spacers
- Element j is at offset 8 within structure
- Assembler give offset a + 8
  - Resolved during linking

```
 | a[0]     |   ...     | a[idx]    |
a+0        a+12      a+12*idx

a[idx]:

   | i   | 2B   | v         | j   | 2B  |
a+12*idx               a+12*idx+8
```

```c
short get_j(int idx)
{
    return a[idx].j;
}
```

```s
# %rdi = idx
leaq (%rdi,%rdi,2),%rax # 3*idx     (idx + 2*idx)
movzwl a+8(,%rax,4),%eax # a + 8 + (4*3*idx) = a + 8 + 12*idx
```

## Saving space

- Put large data type first

```c
struct S4 {
    char c;
    int i;
    char d;
} *p;

struct S5 {
    int i;
    char c;
    char d;
} *p;
```

- Effect (K = 4)

```
| c | 3B   | i      | d | 3B   |

| i      | c | d | 2B |
```

# Floating point

## Programming with SSE3

- **XMM registers**
  - 16 total (`%xmm0` -> `%xmm15`), each 16 bytes (128 bits)

- **Packed lanes**: operate on multiple values at once; `ps` = packed single, `pd` = packed double
  - 16 1-byte integers: `| | | | | | | | | | | | | | | | |`
  - 8 16-bit integers: `| . | . | . | . | . | . | . | . |`
  - 4 32-bit integers: `| . . . | . . . | . . . | . . . |`
  - 4 single-precision floats: `| . . . | . . . | . . . | . . . |`
  - 2 double-precision floats: `| . . . . . . . | . . . . . . . |`

- **Scalar lanes**: use only the lowest lane for 1 value; `ss` = scalar single, `sd` = scalar double
  - 1 single-precision float: `| . . . | . . . . . . . . . . . .`
  - 1 double-precision float: `| . . . . . . . | . . . . . . . .`

## Scalar & SIMD operations

- Scalar operations: single precision

```s
addss %xmm0, %xmm1

| . . . | . . . . . . . . . . . .
    +
| . . . | . . . . . . . . . . . .
```


- Scalar operations: double precision

```s
addsd %xmm0, %xmm1

| . . . . . . . | . . . . . . . .
        +
| . . . . . . . | . . . . . . . .
```


- SIMD (Single Instruction, Multiple Data) operations: single precision

```s
addps %xmm0, %xmm1

| . . . | . . . | . . . | . . . |
    +       +       +       +
| . . . | . . . | . . . | . . . |
```

## FP basics

- Arguments passed in `%xmm0`, `%xmm1`, ...
- Result returned in `%xmm0`
- All XMM registers are caller-saved

```c
float fadd(float x, float y)
{
    return x + y;
}

double dadd(double x, double y)
{
    return x + y;
}
```

```s
# x in %xmm0, y in %xmm1
addss %xmm1, %xmm0
ret

# x in %xmm0, y in %xmm1
addsd %xmm1, %xmm0
ret
```

## FP memory referencing

- Integer and pointer argument passed in regular registers
- FP values passed in XMM registers
- Different mov instructions to move between XMM registers, and between memory and XMM registers

```c
double dincr(double *p, double v)
{
    double x = *p;
    *p = x + v;
    return x;
}
```

```s
# p in %rdi, v in %xmm0

movapd %xmm0, %xmm1 # Copy v
movsd (%rdi), %xmm0 # x = *p
addsd %xmm0, %xmm1 # t = x + v
movsd %xmm1, (%rdi) # *p = t
ret
```

## Other aspects of FP code

- Lots of instructions
  - Different operations, different format
- FP comparisons
  - Instructions `ucomiss` and `ucomisd`
  - Set condition codes CF, ZF, PF (parity flag)
- Using constant values
  - Set XMM0 register to 0 with instruction `xorpd %xmm0, %xmm0`
  - Non-zero constants loaded from memory


# Summary

- Arrays
  - Elements packed into contiguous region of memory
  - Use index arithmetic to locate individual element
- Structures
  - Elements packed into single region of memory
  - Access using offsets determined by compiler
  - May require internal and external padding to ensure alignment
- Combinations
  - Can nest structures and array code arbitrarily
- Floating point
  - Data held and operated on in XMM registers
