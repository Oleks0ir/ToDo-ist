/*This is the file containing all the functions the program runs. (That actually do something
besides printing stuff) To keep your further additions clear and tidy - please add functions 
to this library and only _call_ them from the main.cpp*/

#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <string>

void completeTask(const char* argv[], int &argc); //Marks the task in argv[2] as completed. If argv[2] is nonexistent - completes the closest task in the "Current Position" as completed. TODO: Shuld notify the user if already completed 
void createNewTask(const char* argv[], int &argc); //Creates a new Task with name specified in argv[2]. If name is not specified -> Assigns "Task-[DATATIME]". And links to argv[3] Task if argv[3] != NULL. Names may not contain spaces.
void deleteTask(const char* argv[], int &argc); //Deletes a specified task at argv[2]. If none is specified - deletes current task (with confirmation) 
void editTask(const char* argv[], int &argc); //Edits Task specified at argv[2]. If none specified - edit current task. If argv[3] is not specified as n-name/d-description(notes) - name will be edited automatically
void giveFullExplainationOf(const char* argv[], int &argc); // Gives full explenation to the function provided by argv[2] (Refers to yapping.h for those in depth explainations)
void linkTasks(const char* argv[], int &argc); //Links the argv[2...arc-1] tasks to the Task listed at the argv[argc] task. If only 1 is specified - argv[2] is being treated as the one that requires linking.
void move(const char* argv[], int &argc); //Changes the "currentPosition" part of config
void readTask(const char* argv[], int &argc); //Reads and outputs the Task properties. If no name given - reads current
std::string searchTask(const char* argv[], int &argc); //Searches for the task specified and returns adress either relative to root, or relaive to currentPos.
std::string searchTask(std::string taskName);
void whereAmI(); //Returns The current users position (From config->currentPosition)

//This part of functions is referred to as directives. There, really isnt a reason for it. Just really like the word.
void OpenInterractiveConfig();
void CreateNewJob();

#endif