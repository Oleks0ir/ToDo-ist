/*This is the file containing all the functions the program runs. (That actually do something
besides printing stuff) To keep your further additions clear and tidy - please add functions 
to this library and only call them from the main.cpp*/

#include "functions.h"
#include <stdio.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <ctime>
#include <string>
#include <iostream>


using json = nlohmann::json;

extern json config, job;

enum JSONS{
    CONFIG,
    JOB
};

enum ACTION{
    TASKCREATED,
    TASKLINKED,
    TASKDELETED,
};



bool taskExists(std::string taskName);
void saveJson(std::uint8_t choose);
void UpdateActionsBufferWith();
void loadToBuffer(std::string action, ACTION action_type);


void loadToBuffer(std::string action, ACTION action_type){ //
    config["currentPos"]["actionsBuffer"][2] = config["currentPos"]["actionsBuffer"][1];
    config["currentPos"]["actionsBuffer"][1] = config["currentPos"]["actionsBuffer"][0]; 
    
    config["currentPos"]["actionsBuffer"][0] = {{action, action_type}};

}

void completeTask(const char* argv[], int &argc) //Marks the task in argv[2] as completed. If argv[2] is nonexistent - completes the closest task in the "Current Position" as completed. TODO: Shuld notify the user if already completed 
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void saveJson(std::uint8_t choose){
    std::fstream File;
    
    if(choose == CONFIG){
        File.open("./.todoist/config.json");
        File << config.dump(4);
    }
    else if(choose == JOB){
        File.open(config["config"]["jobsFilesLocation"].get<std::string>()+ config["currentPos"]["currentJob"].get<std::string>()+".json",
            std::ios::out);
        File << job.dump(4);
    }

    File.close();
}

void createNewTask(const char* argv[], int &argc) //Creates a new Task with name specified in argv[2]. If name is not specified -> Assigns "Task-[DATATIME]". And links to argv[3] Task if argv[3] != NULL. Names may not contain spaces.
{
    json NewTask;
    std::string name;

    //printf("\n%i", argc);

    if(argc<=2){ //edgecase: USer creates 2 unnamed tasks at the same second. Solution: either a slower or smarter user.
        time_t timestamp;
        char buffer[20];
        struct tm * datetime;

        time(&timestamp);
        datetime = localtime(&timestamp);

        strftime(buffer, 50, "%Y-%m-%d-%H:%M:%S", datetime);
        name = "Task-" + (std::string) buffer;

        printf("\nNo name specified. Generated name: %s", name.c_str());
        

    }else{name = argv[2]; printf("New Task created: %s", name.c_str());};

    printf("\nChecking if Task with the name '%s'already exists...", name.c_str());
    if(taskExists(name)){
        printf("YES! The task with name '%s' already exists! Please choose another name", name.c_str()); //sorta solves the mentioned edgeCase but I would rather prefer a more elegant solution.
    }else{printf("No! Proceed to creating the task...");};
    
    //Creating a Json task and saving it into job json.
    job[name] = {{"parent", "root"}, //template. Planned is to add multi-parenting
        {"notes", ""},
        {"state", "p"},
        {"number_of_children", 0},
        {"successful_children", 0}};

    saveJson(JOB);
    printf("Done!");

    if(argc >= 4){printf("Linking task '%s' to task '%s'", argv[argc-2], argv[argc-1]); int artificial_argc = 4; linkTasks(argv, artificial_argc);}; //Only 4th argument will be consideredas a linking one

    config["currentPos"]["lastTaskCreated"] = name;
    loadToBuffer(name, TASKCREATED);
    saveJson(CONFIG);
    
    printf("\nSuccess");
    //printf("\nSorry! The function '%s' is not working Right now :(", argv[1]);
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

void linkTasks(const char* argv[], int &argc) //Links the argv[2...argc] tasks to the Task listed at the argv[argc] task. If only 1 is specified - argv[2] is being treated as the one that requires linking.
{ //Funny enough, but this function is used externaly (called through -l), as well as internally. The argc is therefore replaced, to represent a useful ammount of tasks that need lining. F.E. as of v0.1 the -n function will link only 1 task, and not a list of them. 
    try{
        std::string child, parent;
    for(int i= argc-2; i>1; i--){
       /* printf("\nargv_L :%s", argv[argc-1]); printf("  //  IS -p?  >%i", ((std::string) argv[argc-1] == "-p"));
        printf("\nargv_i :%s", argv[i]); printf("  //  IS -p?  >%i", ("-p\0" == (std::string) argv[i]));
        printf("\nltk> %s", config["currentPos"]["lastTaskCreated"].get<std::string>().c_str());printf("  //  IS nullptr?  >%b", (config["currentPos"]["lastTaskCreated"]== nullptr));
        printf("\n ltk exists:%i", taskExists(config["currentPos"]["lastTaskCreated"].get<std::string>().c_str()));
        printf("\nav_i:%s   av_ac:%s", typeid(argv[i]).name(), typeid(argv[argc]).name());
        */
        if ((std::string) argv[i] == "-p"){if (config["currentPos"]["lastTaskCreated"]!= nullptr && taskExists(config["currentPos"]["lastTaskCreated"].get<std::string>()))
        { //Only executes if the user left a -p flag, saying 'I want to put a lastTaskCreated here, because I do not remember its name or am too lazy to remember' //TODO: replace the -p flag before feeding it to linker and other  functions 
           // printf("\nd1");
            child = config["currentPos"]["lastTaskCreated"].get<std::string>();
           // printf("\nd2");
            parent = argv[argc-1];
           // printf("\nd3");

        }else{printf("\nNo last task was created or is missing1");};
        }else if((std::string) argv[argc-1] == "-p" && taskExists(config["currentPos"]["lastTaskCreated"].get<std::string>())){
           // printf("\nd4");

            child = argv[i];
            //printf("\nd5");

            parent =config["currentPos"]["lastTaskCreated"].get<std::string>();
            //printf("\nd6");

        }else{printf("\nNo last task was created or is missing2");}
        if (taskExists(parent) && taskExists(child)){
        //printf("\nd7");

        job[child]["parent"] = parent;
    }
    saveJson(JOB);
    }
    }
    catch(const std::exception& e)
    {
        printf("\n<!>Error while linking: %s", e.what());
    }
    //printf("\nSorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}



void move(const char* argv[], int &argc) //Changes the "currentPosition" part of config
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

void readTask(const char* argv[], int &argc) //Reads and outputs the Task properties. If no name given - reads current
{
    printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
}

bool taskExists(std::string taskName){
    return (job.contains(taskName));
}

std::string searchTask(std::string taskName){ //A this point we are sure that the task traces back to root- SHUSH I said we are sure T^T
    if (taskExists(taskName)){
        printf("\nSearching for the parent of @%s!", taskName.c_str());
        if(taskName=="root"){
            printf("\n'root' found! Tracing back...\n");
            return "root";
        };
        return searchTask(job[taskName]["parent"].get<std::string>()) +"/"+ taskName;; //YES! Recursion, snitch! 
    }else{printf("Important! There might be some damage to job file, as the task referred to does not exist!");  return "["+taskName+"]";}
}

std::string searchTask(const char* argv[], int &argc) //Searches for the task specified and returns adress either relative to root, or relaive to currentPos.
{
    std::string path_string;
    try
    {   
        if(argc>2)
        {job.at(argv[2]);
        printf("Task %s is found! Tracing lineage...", argv[2]);

        path_string = searchTask(job.at(argv[2]).at("parent").get<std::string>());
        printf("\n<%s>%s/" ,config["currentPos"]["currentJob"].get<std::string>().c_str() ,path_string.c_str());

        return path_string;}
        else{printf("Please enter the name to search for"); return "NONE";}
    }
    catch(const std::exception& e)
    {
        printf("Error while searching: %s", e.what());
        return "NULL";
    }
    //printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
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