/*This is the file containing all the functions the program runs. (That actually do something
besides printing stuff) To keep your further additions clear and tidy - please add functions 
to this library and only call them from the main.cpp*/

#include "functions.h"
#include <stdio.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <ctime>
#include <string>


using json = nlohmann::json;

extern json config, job;

void completeTask(const char* argv[], int &argc) //Marks the task in argv[2] as completed. If argv[2] is nonexistent - completes the closest task in the "Current Position" as completed. TODO: Shuld notify the user if already completed 
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void createNewTask(const char* argv[], int &argc) //Creates a new Task with name specified in argv[2]. If name is not specified -> Assigns "Task-[DATATIME]". And links to argv[3] Task if argv[3] != NULL. Names may not contain spaces.
{
    json NewTask;

    char name[128];


    if(argc<2){ //edgecase: USer creates 2 unnamed tasks at the same time. Solution: either slower or smarter user.
        char name[128];
        time_t timestamp;
        struct tm * datetime;
        time(&timestamp);
        datetime = localtime(&timestamp);
        strftime(name, 128, "%D/%T", datetime);
    }else{std::string name = argv[2];};

    if(argc){};


    printf("Sorry! The function '%s' is not working Right now :(", argv[1]);
}

void deleteTask(const char* argv[], int &argc) //Deletes a specified task at argv[2]. If none is specified - deletes current task (with confirmation) 
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void editTask(const char* argv[], int &argc) //Edits Task specified at argv[2]. If none specified - edit current task. If argv[3] is not specified as n-name/d-description(notes) - name will be edited automatically
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void giveFullExplainationOf(const char* argv[], int &argc) // Gives full explenation to the function provided by argv[2] (Refers to yapping.h for those in depth explainations)
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void linkTasks(const char* argv[], int &argc) //Links the argv[2...arc-1] tasks to the Task listed at the argv[argc] task. If only 1 is specified - argv[2] is being treated as the one that requires linking.
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void move(const char* argv[], int &argc) //Changes the "currentPosition" part of config
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void readTask(const char* argv[], int &argc) //Reads and outputs the Task properties. If no name given - reads current
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

std::string searchTask(std::string taskName){ //A this point we are sure that the task traces back to root- SHUSH I said we are sure T^T
    printf("\nSearching for the parent of @%s!", taskName);
    if(taskName=="root"){
        printf("\n'root' found! Tracing back");
        return "root";
    };
    return searchTask(job[taskName]["parent"].get<std::string>()) +"/"+ taskName;; //YES! Recursion, snitch! 
}

std::string searchTask(const char* argv[], int &argc) //Searches for the task specified and returns adress either relative to root, or relaive to currentPos.
{
    std::string path_string;
    try
    {
        job.at(argv[2]);
        printf("Task %s is found! Tracing lineage...", argv[2]);

        path_string = searchTask(job.at(argv[2]).at("parent").get<std::string>());

        return path_string;
    }
    catch(const std::exception& e)
    {
        printf("%e", e);
        return "NULL";
    }
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void whereAmI() //Returns The current users position (From config->currentPosition)
{   
    printf("\n<%s>", config.at("currentPos").at("currentJob").get<std::string>().c_str());
    
    std::vector<std::string> path = config["currentPos"]["TaskChain"].get<std::vector<std::string>>();
    
    for (std::string element: path){
        //printf("%s>", element.c_str());
        printf("%s/", element.c_str()); //Whichever is to your liking
    }
    //printf("Sorry! The function '-w' is not implemented YET! But hey! Thanks for finding my project so soon!" );
}

//DIRECTIVES go here:

void OpenInterractiveConfig(){
    printf("Sorry! You can`t control it yet...");
}

void CreateNewJob(){
    printf("Sorry, we only have one job for now.");
}