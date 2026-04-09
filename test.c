

int a = 12;


void printBinary(int x)
{
    while(x > 0)
    {
    if(x & 1)
        printf("1")
    else
        printf("0")

        x = x >> 1;
    }


    return;
    
}


