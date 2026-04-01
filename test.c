// Test program for the C compiler
int factorial(int n)
{
    if (n <= 1)
    {
        return 1;
    }
    return n * factorial(n - 1);
}

int fibonacci(int n)
{
    if (n <= 1)
    {
        return n;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int main()
{
    int x = 5;
    int fact = factorial(x);
    int fib = fibonacci(7);

    // Test arithmetic
    int a = 10 + 20 * 2;
    int b = (10 + 20) * 2;

    // Test comparisons and conditionals
    if (a < b)
    {
        x = 1;
    }
    else
    {
        x = 0;
    }

    // Test while loop
    int sum = 0;
    int i = 1;
    while (i <= 10)
    {
        sum = sum + i;
        i = i + 1;
    }

    // Test for loop (sum of 1-5)
    int total = 0;
    for (int j = 1; j <= 5; j = j + 1)
    {
        total = total + j;
    }

    return sum + total; // 55 + 15 = 70
}
