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
#include <algorithm>
#include <filesystem>
#include <vector>
#include <functional>
#include <map>
#include <set>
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

// Tree counters and states are rebuilt by recalculateTree().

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
void recalculateTree(const std::string& preserveState = ""); //Rebuilds counters and ancestor states from the current parent/child relationships.
void loadToBuffer(std::string action, ACTION action_type); //loads action commited to the actions buffer in config.json/currentPos/ onto position 0. The list is previously rotated to pop last element in the list ([2]). 
void adoptChildren(std::string &ofParent, std::string &toParent);//If a parent changes, or parent gets deleted or changes name - it relinks all of its children to the specified parent name
inline bool taskExists(std::string taskName); //checks if the task with name specified exists.
inline void insertLast(std::string &task); //inserts LastTaskCreated from config into the text string
inline void insertClosest(std::string &task); //inserts last Task of Current position stack from config into the text string
struct flags* detectAdditionalFlags(const char* argv[], int &argc); //Reurns a pointer to the first element of a que (FIFO) of flags detected starting at the position argv[2]. 

inline void insertLast(std::string &task){
    task = "root";
    if (config["currentPos"].contains("lastTaskCreated") &&
        config["currentPos"]["lastTaskCreated"].is_string()) {
        std::string last = config["currentPos"]["lastTaskCreated"].get<std::string>();
        if (taskExists(last)) task = last;
    }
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
        File.open("./.todoist/config.json", std::ios::out | std::ios::trunc);
        File << config.dump(4);
    }
    else if(choose == JOB){
        File.open(config["config"]["jobsFilesLocation"].get<std::string>()+ config["currentPos"]["currentJob"].get<std::string>()+".json",
            std::ios::out | std::ios::trunc);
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

void recalculateTree(const std::string& preserveState){
    if (!job.is_object()) return;

    std::map<std::string, std::vector<std::string>> children;
    for (auto it = job.begin(); it != job.end(); ++it) {
        if (it.value().is_object() && it.value().contains("parent")) {
            children[it.value()["parent"].get<std::string>()].push_back(it.key());
        }
    }

    // Update states bottom-up so a completed child can complete its ancestors.
    std::set<std::string> visiting;
    std::set<std::string> visited;
    std::function<void(const std::string&)> updateState = [&](const std::string& name) {
        if (visiting.count(name) || visited.count(name) || !job.contains(name)) return;
        visiting.insert(name);

        auto childIt = children.find(name);
        if (childIt != children.end()) {
            for (const std::string& child : childIt->second) updateState(child);
        }

        visiting.erase(name);
        visited.insert(name);
        childIt = children.find(name);
        if (name != preserveState && childIt != children.end() && !childIt->second.empty()) {
            bool allComplete = true;
            for (const std::string& child : childIt->second) {
                if (!job.contains(child) || job[child].value("state", "") != "c") {
                    allComplete = false;
                    break;
                }
            }
            job[name]["state"] = allComplete ? "c" : "p";
        }
    };

    for (auto it = job.begin(); it != job.end(); ++it) updateState(it.key());

    // Counters describe all descendants, not just direct children.
    for (auto it = job.begin(); it != job.end(); ++it) {
        it.value()["number_of_children"] = 0;
        it.value()["successful_children"] = 0;
    }

    for (auto it = job.begin(); it != job.end(); ++it) {
        const std::string name = it.key();
        const bool done = it.value().value("state", "") == "c";
        std::set<std::string> path;
        std::string current = name;

        while (path.insert(current).second && job.contains(current)) {
            if (!job[current].is_object() || !job[current].contains("parent")) break;
            const std::string parent = job[current]["parent"].get<std::string>();
            if (parent == "NULL" || parent == current || !job.contains(parent)) break;

            job[parent]["number_of_children"] = job[parent]["number_of_children"].get<int>() + 1;
            if (done) {
                job[parent]["successful_children"] = job[parent]["successful_children"].get<int>() + 1;
            }
            current = parent;
        }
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
    }else if(taskExists(taskName)){canProceed=true;};

    if (taskExists(taskName)&&canProceed)
    {
        job[taskName]["state"] = "c";
       
        recalculateTree(taskName);

    }else if(!taskExists(taskName)){printf("\nSorry, task '%s' does not exist", taskName.c_str());}else{printf("\nSorry, couldn`t proceed with task completion");};
    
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
        

    }else{name = argv[2];};

    printf("\n>>Checking if Task with the name '%s'already exists...", name.c_str());
    if(taskExists(name)){
        printf("Task '%s' already exists! Please choose another name", name.c_str());
        return;
    }else{
        printf("New Task created: %s", name.c_str());
        printf("No! Proceed to creating the task...");
        std::string parent = "root"; //Only 4th argument will be considered as a linking one
        if(argc >= 4){
            parent = argv[3];
            if(parent == "-p"){insertLast(parent);}
            if(parent == name || !taskExists(parent)){printf("\nCan`t link to '%s', the task stays under root\n", parent.c_str()); parent = "root";}
        }
        job[name] = {{"parent", parent}, //template. Planned is to add multi-parenting
            {"notes", ""},
            {"state", "p"},
            {"number_of_children", 0},
            {"successful_children", 0}};
    
        printf("Done!");
    
        printf("\nTask '%s' is placed under '%s'", name.c_str(), parent.c_str()); //Linked directly: going through linkTasks counted the task twice
        
        printf("\n>>Linking step passed");
        config["currentPos"]["lastTaskCreated"] = name;
        printf("\n>>LTK step passed");
        recalculateTree();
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

void purge(std::string taskName){ //deletes all tasks downstream from taskName (children, grandchildren, ...). taskName itself is kept
    std::vector<std::string> children;
    for (auto& [name, task] : job.items()) {
        if (task.value("parent", "") == taskName) children.push_back(name);
    }

    for (const std::string& child : children) {
        purge(child);
        job.erase(child);
        loadToBuffer(child, TASKDELETED);
        printf("\n>'%s' < has been deleted (subtask of %s)", child.c_str(), taskName.c_str());
    }
}

void deleteTask(const char* argv[], int &argc) //Deletes a specified task at argv[2]. If none is specified - deletes current task (with confirmation) 
{
    std::string taskName;
    char answer = 'Y';

    if(argc == 2){insertClosest(taskName);}
    else {taskName = argv[2]; if(taskName == "-p"){insertLast(taskName);}}

    printf("\nDeleting task %s", taskName.c_str());

    if(!taskExists(taskName)){printf("\nTask '%s' does not exist", taskName.c_str()); return;}
    if(taskName == "root"){printf("\nThe root task can not be deleted"); return;}

    int children = job[taskName]["number_of_children"].get<int>();
    if(children != 0){
        printf("\nTask '%s' has children! Do you want to:\nY - delete task and all its children?  R - delete this task and relink all its children to this tasks parent?  N - cancel\n>>", taskName.c_str());
        scanf(" %c", &answer);
        if(answer != 'Y' && answer != 'R'){printf("\nDeletion cancelled"); return;}
    }else if(argc == 2){
        printf("\nDelete current task '%s'? [Y/N]>>", taskName.c_str());
        scanf(" %c", &answer);
        if(answer != 'Y'){printf("\nDeletion cancelled"); return;}
    }

    std::string parent = job[taskName]["parent"].get<std::string>();
    if(children != 0 && answer == 'Y'){purge(taskName);}
    else if(children != 0){adoptChildren(taskName, parent);}

    job.erase(taskName);
    recalculateTree();

    // Keep -p pointed at a task that still exists after deletion or purge.
    if (!config["currentPos"].contains("lastTaskCreated") ||
        !config["currentPos"]["lastTaskCreated"].is_string() ||
        !taskExists(config["currentPos"]["lastTaskCreated"].get<std::string>())) {
        config["currentPos"]["lastTaskCreated"] = taskExists(parent) ? parent : "root";
    }
    loadToBuffer(taskName, TASKDELETED);

    //If the deleted task was on the current position chain - step back to its closest surviving ancestor
    std::vector<std::string> chain = config["currentPos"]["TaskChain"].get<std::vector<std::string>>();
    auto at = std::find(chain.begin(), chain.end(), taskName);
    if(at != chain.end()){chain.erase(at, chain.end()); config["currentPos"]["TaskChain"] = chain;}

    saveJson(JOB);
    saveJson(CONFIG);
    printf("\nSuccess");
}

void adoptChildren(std::string &ofParent, std::string &toParent){
    printf("\n '%s' is adopting children of '%s'", toParent.c_str(), ofParent.c_str());
    for (auto it = job.begin(); it != job.end(); ++it) {
    if (it.value().value("parent", "") == ofParent) {
        printf("\n>'%s'", it.key().c_str());
        job[it.key()]["parent"] = toParent;
        loadToBuffer(it.key(), TASKLINKED);
        printf(" < has been adopted by %s", toParent.c_str());
    }
}
};

void editTask(const char* argv[], int &argc) //Edits Task specified at argv[2]. If none specified - edit current task. If argv[3] is not specified as n-name/d-description(notes) - name will be edited automatically
{
    std::string taskName, userInput;
    uint8_t i = 1; //A counter for loops. Smallest datatype.
    char str[512];

    if(argc<4){printf("\nNot enough arguments to call edit function! Type -h for help"); return;};
    if((std::string)argv[2]=="-p"){insertLast(taskName);}else{taskName =argv[2]; /*printf("kiki");*/};
    if(!taskExists(taskName)){printf("Sorry, the task %s does not exist in this job", taskName.c_str()); return;};

    switch (argv[3][1])
    {
    case 'n': {
        do{
        if(i==0){printf("A task with the name '%s' already exists. Be creative!", userInput.c_str());}else{i=0;};
        printf("\nCurrent name:%s \nType in a new name. No spaces, please:\n>>", taskName.c_str()); //Why have this part at all? Mostly - for confirmation, as well as to account for the use of flags such as -p, that do not preoppose user to know the taskName at hand
        
        scanf("%s", &str);
        userInput = str;
        
        printf("\ntaskExists(%s) ", userInput.c_str());
        printf("%b", taskExists(userInput));
        }while(taskExists(userInput));

        printf("\nNew name: '%s'", userInput.c_str());
        job[userInput] = job[taskName]; //re-key the whole task entry under its new name, values intact
        job.erase(taskName);
        adoptChildren(taskName, userInput);

        if (config["currentPos"].contains("lastTaskCreated") &&
            config["currentPos"]["lastTaskCreated"].is_string() &&
            config["currentPos"]["lastTaskCreated"].get<std::string>() == taskName) {
            config["currentPos"]["lastTaskCreated"] = userInput;
        }
        std::vector<std::string> chain = config["currentPos"]["TaskChain"].get<std::vector<std::string>>();
        std::replace(chain.begin(), chain.end(), taskName, userInput);
        config["currentPos"]["TaskChain"] = chain;
        
        break;
    }
    case 'd':
        printf("\nCurrent discription:%s \nType in a new one (Limit is 256 charcters):\n>>", job[taskName]["notes"].get<std::string>().c_str()); //Why have this part at all? Mostly - for confirmation, as well as to account for the use of flags such as -p, that do not preoppose user to know the taskName at hand
        fgets(str, 512, stdin);

        userInput = str;
        userInput.pop_back();

        printf("\nNew notes: '%s'", userInput.c_str());
        job[taskName]["notes"] = userInput;
        
        break;
    default:
        printf("\nYou can only edit name '-n' and description (notes) '-d'. Type -h for help with what you want to do");
        break;
    }

    recalculateTree();
    saveJson(JOB);
    saveJson(CONFIG);
    //printf("Sorry! The function '%s' is not implemented YET! But hey! Thanks for finding my project so soon!", argv[1]);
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

        }else{if((std::string) argv[argc-1] == "-p"){printf("\nNo last task was created or is missing2"); return;} 
                else{
                    child = argv[i];
                    parent = argv[argc-1];
        };
        }

        if(child == parent){printf("Paradox detected. Abandoning the timeline ;P"); return;}
        //printf("\nfoo: %b", taskExists(parent) && taskExists(child));
        //printf("taskExists(%s): %b // taskExists(%s): %b", parent.c_str(), taskExists(parent), child.c_str(), taskExists(child));
        if (taskExists(parent) && taskExists(child)){
            job[child]["parent"] = parent;
            recalculateTree();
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

std::vector<std::string> chainOf(std::string taskName){ //Returns the list of task names from root down to taskName (root first)
    std::vector<std::string> chain;
    for (std::string cur = taskName; ; cur = job[cur]["parent"].get<std::string>()){
        chain.insert(chain.begin(), cur);
        if(cur == "root"){break;}
    }
    return chain;
}

void move(const char* argv[], int &argc) //Changes the "currentPosition" part of config. Moves current position to the task at argv[2] (-p for the last created task)
{
    std::string taskName;
    if(argc < 3){printf("\nPlease enter the name of the task to move to"); return;}

    taskName = argv[2];
    if(taskName == "-p"){insertLast(taskName);}
    if(!taskExists(taskName)){printf("\nSorry, task '%s' does not exist", taskName.c_str()); return;}

    config["currentPos"]["TaskChain"] = chainOf(taskName);
    saveJson(CONFIG);
    whereAmI();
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

std::string searchTask(const char* argv[], int &argc) //Searches for the task specified and returns adress either relative to root, or relaive to currentPos (with -r flag).
{
    std::string taskName;
    bool relative = false;
    for(int i = 2; i < argc; i++){
        if((std::string)argv[i] == "-r"){relative = true;}
        else if(taskName.empty()){taskName = argv[i];}
    }

    if(taskName.empty()){printf("Please enter the name to search for"); return "NONE";}
    if(!taskExists(taskName)){printf("No such task exists!"); return "NULL";}

    std::vector<std::string> target = chainOf(taskName);
    std::vector<std::string> path;

    if(relative){
        std::vector<std::string> here = config["currentPos"]["TaskChain"].get<std::vector<std::string>>();
        size_t common = 0;
        while(common < here.size() && common < target.size() && here[common] == target[common]){common++;}
        for(size_t i = common; i < here.size(); i++){path.push_back("..");}
        path.insert(path.end(), target.begin() + common, target.end());
        if(path.empty()){path.push_back(".");}
    }else{
        path = target;
    }

    std::string path_string;
    for(size_t i = 0; i < path.size(); i++){
        if(i > 0){path_string += "/";}
        path_string += path[i];
    }

    printf("\n<%s>%s", config["currentPos"]["currentJob"].get<std::string>().c_str(), path_string.c_str());
    return path_string;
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

void CreateNewJob(){ //Creates a new job (an empty task tree) and switches the current position to it. The name is typed in the same way as in edit -n
    std::string userInput, path;
    char str[512];
    bool firstTry = true;

    do{
        if(!firstTry){printf("A job named '%s' can`t be created: it already exists, or the name has one of / \\ : * ? \" < > |. Be creative!", userInput.c_str());}
        firstTry = false;
        printf("\nType in a name for the new job. No spaces, please:\n>>");
        if(scanf("%511s", str) != 1){return;}
        userInput = str;
        path = config["config"]["jobsFilesLocation"].get<std::string>() + userInput + ".json";
    }while(userInput.find_first_of("/\\:*?\"<>|") != std::string::npos || std::filesystem::exists(path));

    config["currentPos"]["currentJob"] = userInput;
    config["currentPos"]["TaskChain"] = json::array({"root"});
    config["currentPos"]["lastTaskCreated"] = "root";
    job = {{"root", {{"parent", "NULL"}, {"notes", ""}, {"state", "p"}, {"number_of_children", 0}, {"successful_children", 0}}}};

    saveJson(JOB);
    saveJson(CONFIG);
    printf("\nJob '%s' created. You are now at <%s>root/", userInput.c_str(), userInput.c_str());
}