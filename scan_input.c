#include"header.h"

extern char prompt[25];  //string to hold prompt
extern char input_string[100]; //string to hold input

char *ext_cmd[153]; //2d array to hold external commands add
int pid = 0; //global pid variable
int status;  //status variable to hold status of child process
struct stop arr[50]; //array of struct to hold stopped processes
int ind;  //index for stopped processes array

void signal_handler(int signum)  //signal handler function
{
  if(signum == SIGINT) //CTRL+C
  {
    if(pid == 0) //if child process is not running
    {
      printf("\n\x1b[32mLI-PROJECT-1:\x1b[36m%s$:\x1b[0m \x1b[0m",prompt);//print prompt again
      fflush(stdout);//flush output buffer
    }
  }
  else if(signum == SIGTSTP)//CTRL+Z
  {
    if(pid == 0)//if child process is not running
    {	 
      printf("\n\x1b[32mLI-PROJECT-1:\x1b[36m%s$:\x1b[0m \x1b[0m",prompt);//print prompt again
      fflush(stdout);//flush output buffer
    }
    else
    {
       arr[ind].spid = pid;//store stopped process id
       strcpy(arr[ind].name,input_string);//store stopped process name
       ind++;//increment index
    }
  }
  else if(signum == SIGCHLD)//child process terminated
  {
    waitpid(-1,&status,WNOHANG);//wait for any child process without blocking
  }
}

void scan_input(char *prompt,char *input_string) 
{
   signal(SIGINT,signal_handler);//register signal handler for SIGINT when no child process is running
   signal(SIGTSTP,signal_handler);//register signal handler for SIGTSTP when no child process is running

   extract_external_commands(ext_cmd); //load external commands from file to ext_cmd  2 d array  
   while(1)
   {
     skip: 
     printf("\x1b[32mLI-PROJECT-1:\x1b[36m%s$:\x1b[0m \x1b[0m",prompt);//print prompt
     int ret = scanf("%[^\n]",input_string); //scan input string until newline
     getchar();

     if(ret == 0)
     {
       continue;
     }
     
     fflush(stdout);

     if(strncmp(input_string,"PS1=",4) == 0) //if the command is to change prompt
     {
        if(input_string[4] != ' ')//to avoid "PS1= " , "PS1 =" cases
	      {
	         strcpy(prompt,input_string + 4);
	         goto skip;
	      }
        else
	      {
	          printf("Command%s not found\n",input_string+4);//invalid prompt change command
	          //return;
            goto skip;
  	    }
     }

     char *cmd = get_command(input_string);//get the command from input string like ls from "ls -l" , wc from "wc -l" ,"wc -w" etc
     int type = check_command_type(cmd); //check whether command is internal or external
     if(type == BUILTIN) //if internal command
     {
       //internal
       execute_internal_commands(input_string);//go to execute internal commands function
     }
     else if(type == EXTERNAL) //if external command
     {
       //external
       pid = fork(); //fork for creating child process
       if(pid > 0)
       {
         //parent
         waitpid(pid,&status,WUNTRACED); //It wil clear child resources even if child is stopped
       }
       else if(pid == 0) 
       {
         //child
	       signal(SIGINT,SIG_DFL); //reset to default signal handling for child process
	       signal(SIGTSTP,SIG_DFL); //reset to default signal handling for child process
         execute_external_commands(input_string); //go to execute external commands function
       }
     }
     else 
     {
       printf("Command not found\n"); //if command is neither internal nor external
     }
   } 
}
