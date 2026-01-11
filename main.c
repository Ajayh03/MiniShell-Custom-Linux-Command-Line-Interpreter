#include"header.h"

char prompt[25] = "Minishell";//default prompt
char input_string[100];//to store input string

int main()
{
  system("clear");//clear the terminal screen every time the shell is run
  scan_input(prompt,input_string);//function to scan input from user
}
