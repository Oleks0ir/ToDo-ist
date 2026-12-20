/*This file includes long printables that can be modified at will. 
 I have separated them into a separate file so that everyone can just modify them 
 to their own will without risking any dungerous changes to the main code,
 as well as to just unclatter significant parts of it.*/ 


#include "yapping.h"
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

extern json config, job;

void yapHello(){
    printf("Hi! this is ToDoist! A free Open-Source todo list with additional functionality!\nIn ToDo-Ist you can Link your tasks! Sounds crazy, right? I know! \nStart me with '-h' function to get you started");
}

void yapHelp(){ // Even though you are supposed to modify the text in this file... I would strongly advise against doing such to this specificlist of outputs.
    
    printf("================HELP=========================");
    printf("\n Legend: [] - argument;  [*] - optional argument, {} List of arguments separated with a space");
    printf("\n^O - opens configs; ^N - starts a new job");
    printf("\n Common flags: -p -Last created task; ");
    printf("\n\t -c [t-name]-> Complete: Marks a specified task as 'complete', and sends an upstream notification (If no task specified - does so to the current one)");
    printf("\n\t -d [t-name] -> Deletes the specified task without marking it as complete. If no task is specified  current task will be deleted");
    printf("\n\t -e [t-name] -[n/d]-> Edit: Edits the [-n] - name, or [-d] - description of a given task");
    printf("\n\t -f [-?]-> Gives you full explenation on how each function '?' works");
    printf("\n\t -h [t-name]-> Help: Thats how you ended up here. A list of some most used commands");
    printf("\n\t -l {[t-name*]} [link-to-t]->Link: Links specified task");
    printf("\n\t -m [t-name]-> Move: Moves to the specified task.");
    printf("\n\t -m -> Move Back: moves one step back in the task chain");
    printf("\n\t -n [t-name] [link-to-t]-> New Task, and Link to: Creates a new task, with the name specified and links it to the closest task automatically");
    printf("\n\t -n [t-name]-> New Task: Creates a new task and links it only to the root task");
    printf("\n\t -r [t-name] [-m*]-> Read: Displays all data saved about a particular task. Moving [-m*] to the task is an option");
    printf("\n\t -s [t-name] [-r/-g]-> Searches for a specified task in the current job. Output is either [r]-relative or [g] - global");
    printf("\n\t -w -> Where Am I? Gives you your current location inside of Task tree");

    printf("\n Hope it helps!");

}

void yapReadTask(std::string taskName, std::string lineage){
    printf("\nTask Name: %s  | Status: %s [%i/%i]" , taskName.c_str(), job[taskName]["state"].get<std::string>().c_str(), job[taskName]["successful_children"].get<int>(), job[taskName]["number_of_children"].get<int>());
    printf("\nLineage: %s\nParent Task: %s", lineage.c_str(), job[taskName]["parent"].get<std::string>().c_str());
    printf("\nNotes:%s", job[taskName]["notes"].get<std::string>().c_str());
}


void yapDuck(){
    printf("\n                                        .-*@@@@#-.     ...           \n                                      .=@@@@@@@@@%. ......           \n                                     .*@@@@@@@@*@@*                  \n              . ..                  .=%@@@@@@@@@@@#:.   ..           \n                                    .+=#@@@@@@@@@@*-:.  .........    \n  ...................    .:=*#%%%%%#%%**@@@@@@@@+.......-.           \n                   .-+#%%#*##%%%%%%%@@@@@@@@@@@@*-.                  \n              .:=*###%%%@%%%@@@@@@@@@@@%##@@@@@@@@%+.    ........... \n           .:+%@@@@@@@*:     :=****+=-:   %@@@@@@@%%=                \n        ...-%@@@@@@@@*                    :@@@@@%@%%*.     ..........\n       :=++*#%@@@@@@@*                    .%@@@@@@@%*.      ......   \n         ...+#%%%%%%%%====--::::::::::::::=#%%%%%%%%=.               \n           .:=%%%%%%%#------:::::::::.....-%%%%%%%%*:  ...........   \n                :*#%%%#=:::....:--------::%%%%%%+=:   ..  ......     \n                    --==-:--:-+*#%%%%%#*%%%%%%%%+-:::-=-:    ..      \n                            ....-=---==+%%%%%%%%%%%*=:......         \n                                     :*#%%%%%%%%%%#-. .......        \n                       ...........   .:=#%%%%%%%%#-......            \n                     ........          -*%%%%%%#=:.                  \n                   ...         .......... ......                     \n                                .........    ....                    \n                                                                     ");
}