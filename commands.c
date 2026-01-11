
#include"header.h"
/*builtin commands*/
	char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
						"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source","exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help","jobs","fg","bg", NULL};  //list of internal commands
char buf[50];   //buffer to hold command extracted from input string
extern int status; //use extern for using global status variable defined in scan_input.c 
extern char *ext_cmd[153]; 
extern int ind;
extern struct stop arr[50];

char *get_command(char *input_string) //function to extract command from input string
{
 int i;	
 for(i=0;i<=strlen(input_string);i++) //iterate through input string
 {
    if(input_string[i] != ' ') //until space is encountered
    {
      buf[i] = input_string[i]; //copy character to buf
    }
    else
    {
      buf[i]='\0'; //store null character at the end if space is encountered	     
      return buf; //return the address of buf
    }
 }
 if(i > strlen(input_string)) //if no space is encountered in the entire input string
 {	 
   return buf; //return the address of buf
 }
}

int check_command_type(char *cmd) //function to check whether command is internal or external
{	
   for(int i=0;builtins[i] != NULL;i++) //iterate through builtins array
   {
     if(strcmp(builtins[i],cmd) == 0) //compare command with each builtin command
     {
       return BUILTIN; //if match found return BUILTIN
     }
   }

   for(int i=0;ext_cmd[i] != NULL;i++) //iterate through external commands array
   {
     if(strcmp(ext_cmd[i],cmd) == 0) //compare command with each external command
     {
       return EXTERNAL; //if match found return EXTERNAL
     }
   }
   return NO_COMMAND; //if no match found return NO_COMMAND ie neither internal nor external
}

void execute_internal_commands(char *input_string) //function to execute internal commands
{
  if(strcmp(input_string,"exit") == 0) //if command is exit
  {
    exit(0); //exit the shell
  }
  else if(strcmp(input_string,"pwd") == 0) //if command is pwd
  {
    char pwd_buf[50];
    getcwd(pwd_buf,50); //get current working directory
    printf("%s\n",pwd_buf); //print current working directory
  }
  else if(strncmp(input_string,"cd",2) == 0)
  {
    chdir(input_string + 3); //change directory to the path specified after cd command
    /*char pwd_buf[50];
    getcwd(pwd_buf,50);  //if you want to know whether cd worked or not
    printf("%s\n",pwd_buf);*/
  }
  else if(strcmp(input_string,"echo $$") == 0) //if command is echo $$
  {
    printf("%d\n",getpid()); //print the process id of the shell
  }
  else if(strcmp(input_string,"echo $?") == 0) //if command is echo $?
  {
    printf("%d\n",WEXITSTATUS(status)); //print the exit status of last executed command 0 for success and non zero for abnormal termination
  }
  else if(strcmp(input_string,"echo $SHELL") == 0) //if command is echo $SHELL
  {
     printf("%s\n",getenv("SHELL")); //print the path of the environment variable SHELL
  }
  else if(strcmp(input_string,"jobs") == 0) //if command is jobs
  {	  
     for(int i=0;i<ind;i++)
     {
       printf("%s\n",arr[i].name); //print the names of all stopped processes
       fflush(stdout);
     }
  }
  else if(strcmp(input_string,"fg") == 0) //if command is fg
  {
    if(ind==0)
    {
      printf("NO Stopped process\n");
      return ;
    }
     kill(arr[ind-1].spid,SIGCONT); //send SIGCONT to the last stopped process
     ind--; //decrement index
     printf("%s\n",arr[ind].name); //print the name of the process brought to foreground
     waitpid(arr[ind].spid,&status,WUNTRACED); //clear the resources of the process even if it is stopped
  }
  else if(strcmp(input_string,"bg") == 0) //if command is bg
  {
    if(ind==0)
    {
      printf("NO Stopped process\n");
      return ;
    }
     signal(SIGCHLD,signal_handler);
     kill(arr[ind-1].spid,SIGCONT); //send SIGCONT to the last stopped process
     printf("%s\n",arr[ind-1].name);
     ind--; //decrement index
  }
  else
  {
    printf("Internal Command not found\n"); //if internal command is not recognized
  }  
}

void extract_external_commands(char **external_commands) //function to extract external commands from file
{	
   int fd = open("ext_commands.txt",O_RDONLY); //open the file containing list of external commands
   char ch; //variable to hold each character read from file
   char temp_buf[20]; //temporary buffer to hold each command
   int i=0,j=0;
   while(read(fd,&ch,1) != 0) //read file character by character until end of file
   {
     if(ch != '\n') //if newline is not encountered
     {
       temp_buf[i] = ch;//copy character to temporary buffer
     }
     else if(ch == EOF)
     {
       temp_buf[i] = '\0';
     }
     else
     {
       temp_buf[i] = '\0'; //store null character at the end if newline is encountered
       external_commands[j] = malloc(strlen(temp_buf)); //allocate memory for each command in external commands array
       strcpy(external_commands[j],temp_buf); //copy command from temporary buffer to external commands array
       j++;
       memset(temp_buf, 0, sizeof(temp_buf)); //clear the temporary buffer
       i = -1; //reset index for temporary buffer
     }
     i++;
   }
   external_commands[j]=NULL; //store NULL at the end of external commands array
   close(fd);   //close the file
}

void execute_external_commands(char *input_string) //function to execute external commands
{
  int count=0,i=0;
  while(input_string[i]) 
  {
    if(input_string[i] == ' ') //count number of spaces in input string as it helps in determining number of arguments
    {
      count++;
    }
    i++;
  } 
  char *argv[count+2]; //array of pointers to hold arguments , +2 for command and NULL at the end
  
  int j=0,n=0,iter=0;
  char argv_buff[50]; //buffer to hold each argument temporarily

  while(1) //loop to extract arguments from input string
  {
      if(input_string[j] != ' ' && input_string[j] != '\0') 
      {
	      argv_buff[iter] = input_string[j]; 
	      iter++;
      }
      else 
      {
	      argv_buff[iter] = '\0'; //store null character at the end of argument
	      argv[n] = malloc((iter + 1)*sizeof(char)); //allocate memory for each argument in argv array
	      strcpy(argv[n],argv_buff); //copy argument from buffer to argv array
	      iter = 0;
        memset(argv_buff, 0, sizeof(argv_buff)); //clear the buffer
	      n++;
      }
      if( input_string[j] == '\0') //if end of input string is reached
      {
        break;
      }
      j++;
  }
  argv[n] = NULL; //store NULL at the end of argv array 

  int ind=1,pipe_count=0;
  int cmd[n];
  cmd[0] = 0;

  for(int i=0;argv[i] != NULL;i++) //when there are pipes in the command
  {
    if(strcmp(argv[i],"|") == 0)
    {
      pipe_count++;
      argv[i] = NULL;     
      cmd[ind] = i+1;      
      ind++;
    }
  }
  if(pipe_count == 0)
  {
    execvp(argv[0],argv);
  }
  else
  {
    int fd[2];
    for(int i=0;i <= pipe_count;i++)
    {
       if(i != pipe_count)
       {
          pipe(fd);
       }

       int pid = fork();
       if(pid > 0)
       {
         //parent
         int status;
         wait(&status);         //n-pipe logic
         if(i != pipe_count)
         {
           dup2(fd[0],0);
           close(fd[1]);
           close(fd[0]);
         }
       }
       else if(pid == 0)
       {
         //child
         sleep(1);
         if(i != pipe_count)
         {
           close(fd[0]);
           dup2(fd[1],1);
         }
         execvp(argv[cmd[i]],argv+cmd[i]);
       }
    }    
  }
  exit(0);
}
