#include <iostream>


using namespace std;

int main(){
    FILE *file;
    char textBuffer[256];

    file = fopen(".todoist/jobs/school.tdj", "r");
    
    
    if(file==NULL){
        printf("File specified not found");
    }
    else{
        while (fgets(textBuffer, 256, file))
        {
            printf("\n %s \r, %p", textBuffer, file);
        }
        
        fclose(file);
    }
}
