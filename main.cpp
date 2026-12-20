#include <cstring>
#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include "lib/yapping.h"
#include "lib/functions.h"
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <nlohmann/json.hpp>


using namespace std;
using nlohmann::json;

json config;
json job;

int createTask();

//Data lives in ./.todoist if the current folder has one, otherwise in ~/.todoist (%USERPROFILE%\.todoist on Windows).
//Moves into the folder that holds .todoist, so every "./.todoist/..." path keeps working. Returns false if there is no data anywhere.
static bool goToDataFolder(){
    if(std::filesystem::exists(".todoist/config.json")){return true;}
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif
    if(home && std::filesystem::exists(std::filesystem::path(home) / ".todoist" / "config.json")){
        std::filesystem::current_path(home);
        return true;
    }
    return false;
}
int giveSeparationChapterIndex(const char * argv[], char sep_char);
int parseCommand(const char* argv[]);
/*
class Task{
    Task* parent_task;
    string name;
    string notes;
    char state[1];
    int number_of_children;
    int children_completed;
    
    Task(Task* &given_parent_task, string &given_name, string &given_notes){
        parent_task = ((Task*) given_parent_task);
        name = given_name;
        notes = given_notes;
        number_of_children = 0;
        children_completed = 0;

        state[0] = 'p'; // 'p'  in progress. 'c' - completed, 'w' - waiting for children tasks to be ready.
        
        parent_task->state[0] = 'w';
        parent_task->number_of_children +=1;
    }
};
  */ 

int parseCommand(const char* argv[], int &argc){
    switch (argv[1][1])
    {
    case 'h': //help
        yapHelp(); //Not yet Implemented
        break;
    case 'c':
        completeTask(argv, argc);//Not yet Implemented
        break;
    case 'd':
        deleteTask(argv, argc);//Not yet Implemented
        break;
    case 'e':
        editTask(argv, argc);//Not yet Implemented
        break;
    case 'f':
        giveFullExplainationOf(argv, argc);//Not yet Implemented
        break;
    case 'l':
        linkTasks(argv, argc);//Not yet Implemented
        break;
    case 'm':
        move(argv, argc);//Not yet Implemented
        break;
    case 'n':
        createNewTask(argv, argc);//Not yet Implemented
        break;
    case 'r':
        readTask(argv, argc);//Not yet Implemented
        break;
    case 's':
        searchTask(argv, argc);
        break;
    case 'w':
        whereAmI();
        break;
    default:
        printf("ToDoIst -> Sorry, Cant help you with that :(");
        break;
    }
    return 0;
};

int parseDirective(const char * argv[]){
    switch(argv[1][1]){
        case 'O':
            OpenInterractiveConfig();//Not yet Implemented
            break;
        case 'N':
            CreateNewJob();
            break;
        case 'D': //If you want to control duck - I advise doing it either if you really need that couple bytes, or if you TRULY CAN CONTRUL IT!
            printf("Noone can control the DUCK ...");
            yapDuck();
            break;
    }
    return 0;
}


int main(int argc, const char * argv[]){    
    
    
    if(argv[1]){
        if(!goToDataFolder()){printf("ToDo-ist can`t find its data (.todoist folder). Run the installer, or see the README to create it by hand."); return 1;}

        //import config
        std::fstream config_stream("./.todoist/config.json"); 
        config = json::parse(config_stream);
        config_stream.close();
        
        //import the taks inside of an active
        std::fstream job_stream((string)config.at("config").at("jobsFilesLocation").get<string>().c_str() + "/" +(string) config.at("currentPos").at("currentJob").get<string>().c_str() + ".json"); //Basically: Where jobs lay + what job user is on
        job = json::parse(job_stream);
        job_stream.close();
        //printf("User :: <%s>", config.at("config").at("user").get<std::string>().c_str());  //Purely testing purpoises
    switch (argv[1][0])
    {
    case '-':
        parseCommand(argv, argc);
        break;
    case '^':
        parseDirective(argv);
        break;
    case 0x0F: //Same derective as ^O
        OpenInterractiveConfig();
        break;
    case 0x0E: //Same derective as ^N
        CreateNewJob();
        break;
    default:
        cout<< argv[1] << "  <-  What?";
        break;
    }
    } else{yapHello();}

};