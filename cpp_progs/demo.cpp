// C++ program to illustrate the 
// segementation fault due to
// buffer overflow
#include <iostream>
using namespace std;

int main()
{

    // char ref[20] = "This is a ";
    char buf[10];
    std::cout << "Cache size after eviction: ";

    return 0;
}