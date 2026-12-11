#include <stdlib.h>

// count number of 1's (bit) in x ("popcount")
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

long pcount_goto(unsigned long x)
{
    long result = 0;
loop:
    result += x & 0x1;
    x >>= 1;
    if (x)
        goto loop;
    return result;
}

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

long pcount_goto_jtm(unsigned long x)
{
    long result = 0;
    goto test;
loop:
    result += x & 0x1;
    x >>= 1;
test:
    if (x)
        goto loop;
    return result;
}

long pcount_goto_dw(unsigned long x)
{
    long result = 0;
    if (!x)
        goto done;
loop:
    result += x & 0x1;
    x >>= 1;
    if (x)
        goto loop;
done:
    return result;
}

#define WSIZE 8 * sizeof(int)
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
