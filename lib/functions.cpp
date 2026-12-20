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
#include "yapping.h"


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

enum NEWS{
    GOOD,
    BAD,
    BORN,
    DIED_GOOD,
    DIED
};

enum ADDITIONAL_FLAGS{ //Flags that may appear as an additional argument. Tracked from argv[2] (after function declaration).
    P, //Universal: Previous. Takes the last task created.
    M, //Specific to read (for now). Move. Moves along the tree to the specified task (same as calling -m function with an argument specified).
    N, //Specific for edit. Name. Edits the name of the task.
    D, //Specific for edit. Disription. Edits discription (notes) property of the task.
    R, //Specific for search. Relative. Output an adress relative to current position.
    G //Specific for search. Global. Output an adress of a task relative to root task. 
};
//BOO!
struct flags{
    ADDITIONAL_FLAGS value;
    uint8_t* count;
    struct flags* nextflag = nullptr;
};

void saveJson(std::uint8_t choose); //saves the selected JSON file rom memory to storage. use enum JSONS for referece
void loadToBuffer(std::string action, ACTION action_type); //loads action commited to the actions buffer in config.json/currentPos/ onto position 0. The list is previously rotated to pop last element in the list ([2]). 
inline bool taskExists(std::string taskName); //checks if the task with name specified exists.
inline void insertLast(std::string &task); //inserts LastTaskCreated from config into the text string
inline void insertClosest(std::string &task); //inserts last Task of Current position stack from config into the text string
struct flags* detectAdditionalFlags(const char* argv[], int &argc); //Reurns a pointer to the first element of a que (FIFO) of flags detected starting at the position argv[2]. 

inline void insertLast(std::string &task){
    task = config["currentPos"]["lastTaskCreated"].get<std::string>();
}
inline void insertClosest(std::string &task){
    task = config["currentPos"]["TaskChain"].get<std::vector<std::string>>().back();
} //inserts last Task of Current position stack from config into the text string
inline bool taskExists(std::string taskName){
    return (job.contains(taskName));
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

struct flags* detectAdditionalFlags(const char* argv[], int &argc){
    struct flags* ptr;
    struct flags* firstptr = new flags;
    std::string chunk;
    
    ptr = firstptr;
    firstptr->count = new uint8_t;
    *(firstptr->count) = 0;

    for(uint8_t i =2; i<argc; i++){chunk = argv[i];
        if (chunk[0] == '-'){
            if(i>2){ptr->nextflag = new struct flags;
            ptr = ptr->nextflag;}

        switch (chunk[1])
        {   
        case 'p':
            ptr->value = P;
            break;
        default:
            break;
        }
        ptr->count= firstptr->count;
        *(ptr->count) +=1;
    };
    }
    printf("\n%i additional operators were detected", *firstptr->count);
    return firstptr;
}

void loadToBuffer(std::string action, ACTION action_type){ //
    config["currentPos"]["actionsBuffer"][2] = config["currentPos"]["actionsBuffer"][1];
    config["currentPos"]["actionsBuffer"][1] = config["currentPos"]["actionsBuffer"][0]; 
    
    config["currentPos"]["actionsBuffer"][0] = {{action, action_type}};

}

void callParents(std::string nameOfParent, NEWS news){ //calls parents of the task. Makes them all happy by being a successful child or dissapoints them by pending, or dying. But yk... it`s alright. They love you regardless of how they react. 
    printf("\n>>Calling %s", nameOfParent.c_str());
    switch (news)
    {
    case BORN:
        job[nameOfParent]["number_of_children"] = job[nameOfParent]["number_of_children"].get<int>() + 1;
        break;
    case GOOD:
        job[nameOfParent]["successful_children"]= job[nameOfParent]["successful_children"].get<int>() + 1;
        break;
    case BAD:
        job[nameOfParent]["successful_children"]= job[nameOfParent]["successful_children"].get<int>() - 1;
        break;
    case DIED_GOOD:
        job[nameOfParent]["successful_children"]= job[nameOfParent]["successful_children"].get<int>() - 1;
    case DIED:
        job[nameOfParent]["number_of_children"]= job[nameOfParent]["number_of_children"].get<int>() -1;
        break;
    }

    if (job[nameOfParent]["number_of_children"].get<int>() == job[nameOfParent]["successful_children"].get<int>())
    {
        job[nameOfParent]["state"] = "c";
       
        if(nameOfParent!= "root"){callParents(job[nameOfParent]["parent"].get<std::string>(), GOOD);} //If all children have succeeded - that is a personal achievement, and task calls their parents first

    };
    

    if(nameOfParent!= "root"){
        callParents(job[nameOfParent]["parent"].get<std::string>(), news);
    }
}

void completeTask(const char* argv[], int &argc) //Marks the task in argv[2] as completed. If argv[2] is nonexistent - completes the closest task in the "Current Position" as completed. 
{
    std::string taskName;
    bool canProceed = false;
    //flags* flag = detectAdditionalFlags(argv, argc);

    //printf("\n argc %i", argc);

    if (argc == 2)
    {
        //printf("\nargc=2 >> taskName ~= %s", config["currentPos"]["TaskChain"].get<std::vector<std::string>>().back().c_str());
        insertClosest(taskName);
    }
    else {
        //printf("\nargc!=2 >> taskName ~= %s", argv[2]);
        taskName = argv[2];
        if(taskName == "-p"){
            insertLast(taskName);
        } 
    }

    if(taskExists(taskName)&&job[taskName]["state"].get<std::string>()=="c"){
        printf("\nTask '%s' is already completed!", taskName.c_str());
        return;
    }

    if(taskExists(taskName)&&job[taskName]["number_of_children"].get<int>()!=0){
        printf("\n The task you want to mark as complete ('%s') has children.\nMark as fully completed regardless?[Y/n]", taskName.c_str());
        char answer;
        scanf("%c", &answer);
        if(answer=='Y'){printf("Completing this task..."); canProceed =true;};
    }

    if (taskExists(taskName)&&canProceed)
    {
        job[taskName]["state"] = "c";
       
        if(taskName!= "root"){callParents(job[taskName]["parent"].get<std::string>(), GOOD);} //If all children have succeeded - that is a personal achievement, and task calls their parents first

    }else if(!taskExists(taskName)){printf("\nSorry, task '%s' is not existant", taskName);}else{printf("\nSorry, couldn`t proceed with task completion");};
    
    saveJson(CONFIG);
    saveJson(JOB);
    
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

    printf("\n>>Checking if Task with the name '%s'already exists...", name.c_str());
    if(taskExists(name)){
        printf("YES! The task with name '%s' already exists! Please choose another name", name.c_str()); //sorta solves the mentioned edgeCase but I would rather prefer a more elegant solution.
    }else{printf("No! Proceed to creating the task...");
        job[name] = {{"parent", "root"}, //template. Planned is to add multi-parenting
            {"notes", ""},
            {"state", "p"},
            {"number_of_children", 0},
            {"successful_children", 0}};
    
        printf("Done!");
    
        if(argc >= 4){printf("Linking task '%s' to task '%s'", argv[argc-2], argv[argc-1]); int artificial_argc = 4; linkTasks(argv, artificial_argc);}; //Only 4th argument will be consideredas a linking one
        
        printf("\n>>Linking step passed");
        config["currentPos"]["lastTaskCreated"] = name;
        printf("\n>>LTK step passed");
        callParents(job[name]["parent"].get<std::string>(), BORN);
        printf("\n>>Parents have been called");
        saveJson(JOB);
        loadToBuffer(name, TASKCREATED);
        saveJson(CONFIG);
    };
    
    //Creating a Json task and saving it into job json.
    saveJson(CONFIG);
    saveJson(JOB);
    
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
            insertLast(child);
           // printf("\nd2");
            parent = argv[argc-1];
           // printf("\nd3");

        }else{printf("\nNo last task was created or is missing1");};
        }else if((std::string) argv[argc-1] == "-p" && taskExists(config["currentPos"]["lastTaskCreated"].get<std::string>())){
           // printf("\nd4");

            child = argv[i];
            //printf("\nd5");

            insertLast(parent);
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

void readTask(const char* argv[], int &argc) //Reads and outputs the Task properties. If no name given - reads current //TODO A pretty TGUI
{
    std::string taskName;
    if(argc ==2){insertClosest(taskName);}
    else if(argc >2){taskName = argv[2]; if(taskName == "-p"){insertLast(taskName);}}

    if (!taskExists(taskName)){return;    }

    yapReadTask(taskName, searchTask(taskName));
    
    //printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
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
        {if(!taskExists(argv[2])){printf("No such task exists!"); return "NULL";};
        job.at(argv[2]);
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