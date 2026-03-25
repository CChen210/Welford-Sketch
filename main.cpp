#include <bits/stdc++.h>
#include "MurmurHash.h"
#include "parm.h"
#include "GroundTruth.h"
#include "SteadySketch.h"
#include "oo.h"
#include "Our_Solution.h"
#include "TightSketch.h"
#include "PSketch.h"



using namespace std;

string changeID(char* ItemID) {
        string change_id = {};
        for (int i = 0; i < 15; i++) {
            char p = ItemID[i];
            unsigned int k = static_cast<unsigned int>(p);
            change_id += to_string(k);
        }
        return change_id;
    }


void saveResultToTxt(const string& sketchName, int memorySize, double throughput, double mse, double rr, double pr, double f1, const string& datasetName) {
    
    std::filesystem::create_directory("result");
    
    
    string datasetNameWithoutExtension = datasetName.substr(0, datasetName.find_last_of("."));
    
    
    string filename = "result/" + datasetNameWithoutExtension + "_" + to_string(memorySize) + "KB" +".txt";
    
    
    ofstream resultFile(filename, ios_base::app);
    if(resultFile.is_open()) {
        
        resultFile << "sketch: " << sketchName << endl;
        
        resultFile << "memory: " << memorySize << endl;

        
        resultFile << "throughput: " << throughput << endl;
        
        resultFile << "MSE: " << mse << endl;

        resultFile << "RR: " << rr << endl;
        resultFile << "PR: " << pr << endl;
        resultFile << "F1 Score: " << f1 << endl;
        
        resultFile << endl;
        resultFile.close();
    }
}

std::vector<Item> ItemVector;
char tmp[15] = {};
int NumofPacket = 0;
int KEY_LEN = 0xd;

int main(){

    ifstream Data;
    Data.open("caida.dat", ios::binary);//open dataset file --- caida path
    if(!Data.is_open()) return -1;

    //Read dataset file 
    int ts_window = 0;
    do{
        Data.read(tmp, KEY_LEN);
        tmp[KEY_LEN]='\0';
        Item item;
        item.ItemID = changeID(tmp);
        ts_window = NumofPacket/10000;
        item.Window = ts_window;
        ItemVector.push_back(item);
        NumofPacket++;
    }while (!Data.eof());
    

    /**********  G R O U N D  T R U T H      **********/
    StandardAlgorithm  GroundTruth = {};
    auto start = std::chrono::high_resolution_clock::now();
    for(int i = 0; i < NumofPacket; i ++) GroundTruth.Insert(&ItemVector[i]);
    auto end = std::chrono::high_resolution_clock::now();
    
    cout<<" Total number of packets:：" << NumofPacket<<" Total number of steady heavy flows："<<GroundTruth.Instance_report.size()<<endl;

    /**********  O U R   S O L U T I O N  **********/
    {
        printf("sketch: our_solution\n");
        Our_Solution OurSolution(memory_size);
        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < NumofPacket; i++) OurSolution.Insert(&ItemVector[i]);
        
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli>tm = end - start;
                
        double throughput = NumofPacket / (1000 * tm.count()); //Mops
        OurSolution.flush();
        cout<<OurSolution.Instance_report.size()<<endl;

        {   //Evaluate
            int SUMRANGE = 0;
            float DX_sum = 0;
            float DX_error_AVE = 0;

            for (auto i = OurSolution.Instance_report.begin(); i != OurSolution.Instance_report.end(); i++) {
                auto Count = GroundTruth.Instance_report.count(make_pair(i->first, i->second.first));
                auto it = GroundTruth.Instance_report.find(make_pair(i->first, i->second.first));
                int Find = 0;
                float DX_per = 0;
                
                if (Count) {
                    Find = 1;
                    DX_per = pow((it->second - i->second.second), 2);
                }
                SUMRANGE += Find;
                DX_sum += DX_per;

            }
            if(SUMRANGE == 0) {
                DX_error_AVE = 0;
                            
            }
            else {
                DX_error_AVE = DX_sum/pow((_Period * _Period),2);
                DX_error_AVE = DX_error_AVE/SUMRANGE;
            }

            cout<<"throughput: "<< throughput <<endl<<"MSE: "<<DX_error_AVE<<endl;

            double rr = SUMRANGE * 1.0 / GroundTruth.Instance_report.size();
            double pr = SUMRANGE * 1.0 / OurSolution.Instance_report.size();
            double f1_score = (pr + rr) > 0 ? 2 * (pr * rr) / (pr + rr) : 0;
            cout<<"group: "<<OurSolution.Instance_report.size()<<endl<<"RR: "<< rr <<endl<< "PR:"<< pr <<endl<<"F1 Score: "<< f1_score <<endl;

            
            saveResultToTxt("Ours", memory_size, throughput, DX_error_AVE, rr, pr, f1_score, "caida.dat");
        }
    }

    /**********  1 B I T  R A T E    **********/
    {
        double bitrate = 0, num = 0;
        int _FilterSize = prop *  memory_size * 1024/_FilterArray;
        int _SketchSize = (_FilterSize * _FilterArray)/((_Period + 2) * _SketchArray * (prop/(1 - prop)));
        SteadySketch SteadySketch(_SketchArray,_SketchSize,_FilterSize,_FilterArray);
        auto start = std::chrono::high_resolution_clock::now();
        for(int i = 0; i < NumofPacket; i++){ 
            SteadySketch.Insert(&ItemVector[i],KEY_LEN);
            if(i != NumofPacket - 1&&ItemVector[i].Window != ItemVector[i+1].Window){
                bitrate += SteadySketch.bitrate();
                num += 1;
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double,std::milli> ts_dif = end - start;
        SteadySketch.flush();
        cout<<bitrate / num<<endl;

    }

    /**********  S T E A D Y   S K E T C H   **********/
    {
        printf("sketch: steady w/o\n");
        int _FilterSize = 0;
        int _SketchSize = memory_size * 1024 / (_SketchArray * (_Period + 2));
        SteadySketch SteadySketch(_SketchArray,_SketchSize,0,0);
        auto start = std::chrono::high_resolution_clock::now();
        for(int i = 0; i < NumofPacket; i++) SteadySketch.Insert(&ItemVector[i],KEY_LEN);
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double,std::milli> ts_dif = end - start;
        SteadySketch.flush();
        cout<<SteadySketch.Instance_report.size()<<endl;

        {   //Evaluate
            int SUMRANGE = 0;
            float DX_sum = 0;
            float DX_error_AVE = 0;

            for (auto i = SteadySketch.Instance_report.begin(); i != SteadySketch.Instance_report.end(); i++) {
                auto Count = GroundTruth.Instance_report.count(make_pair(i->first, i->second.first));
                auto it = GroundTruth.Instance_report.find(make_pair(i->first, i->second.first));
                int Find = 0;
                float DX_per = 0;
                
                if (Count) {
                    Find = 1;
                    DX_per = pow((it->second - i->second.second), 2);
                }
                SUMRANGE += Find;
                DX_sum += DX_per;
            }
            if(SUMRANGE == 0) {
                DX_error_AVE = 0;
                            
            }
            else {
                DX_error_AVE = DX_sum/pow((_Period * _Period),2);
                DX_error_AVE = DX_error_AVE/SUMRANGE;
            }

            cout<<"throughput: "<<NumofPacket / (1000 * ts_dif.count())<<endl<<"MSE: "<<DX_error_AVE<<endl;

            double rr = SUMRANGE * 1.0 / GroundTruth.Instance_report.size();
            double pr = SUMRANGE * 1.0 / SteadySketch.Instance_report.size();
            double f1_score = (pr + rr) > 0 ? 2 * (pr * rr) / (pr + rr) : 0;
            cout<<"group: "<<SteadySketch.Instance_report.size()<<endl<<"RR: "<< rr <<endl<< "PR:"<< pr <<endl<<"F1 Score: "<< f1_score <<endl;

            
            saveResultToTxt("SS", memory_size, NumofPacket / (1000 * ts_dif.count()), DX_error_AVE, rr, pr, f1_score, "caida.dat");
        }

    }

    

    /**********  O N / O F  S K E T C H  **********/
    {
        printf("sketch: on/off\n");
        int hash_num = _SketchArray;
        int hash_size = memory_size * 1024 / ((_Period + 2) * (4.125) *  hash_num);
        multimap<string, pair<int,int>> Instance_report = {};
        OO_PE<Item, uint32_t> OnOfSketch[16] = {OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),
        OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size),
        OO_PE<Item, uint32_t>(hash_num, hash_size),OO_PE<Item, uint32_t>(hash_num, hash_size)};
        auto start = std::chrono::high_resolution_clock::now();
        for(int I = 0; I < NumofPacket; I++){
            bool returned = 0;
            Item* e = &ItemVector[I];
            int window = e->Window;
            int p = window%(_Period + 2);
            if(!I||window!=ItemVector[I-1].Window)
                OnOfSketch[p].New_LargeWindow();
            OnOfSketch[p].NewWindow(window);
            // printf("%d\n",i);
            bool isnew = OnOfSketch[p].Insert(e, KEY_LEN);
            
            bool IgnoreThisItem = false;
            int EX = 0, EX2 = 0;
            for(int j=2; j<_Period + 2;++j){
                uint32_t num = OnOfSketch[(window + j)%(_Period+2)].Query(e, KEY_LEN);
                if(!num) IgnoreThisItem = true;
                EX += num;
                EX2 += num*num;
            }
            
            if (!IgnoreThisItem && EX2 * _Period - EX * EX < StableThreshold * _Period * _Period && EX >= FrequencyThreshold*_Period){
               int DX_cur = (EX2 * _Period - EX * EX);
                //LXD
                string ItemID_1 = ItemVector[I].ItemID;
                // cout<<ItemID_1<<" "<<window<<endl;
                Instance_report.insert(make_pair(ItemID_1,make_pair(window,DX_cur)));
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double,std::milli> ts_dif = end - start;
        // cout<<Instance_report.size()<<endl;

        {   //Evaluate
            int SUMRANGE = 0;
            float DX_sum = 0;
            float DX_error_AVE = 0;
            int sum = 0;
            map<pair<string, int>,bool>mp;
            for (auto i = Instance_report.begin(); i != Instance_report.end(); i++) {
                auto Count = GroundTruth.Instance_report.count(make_pair(i->first, i->second.first));
                auto it = GroundTruth.Instance_report.find(make_pair(i->first, i->second.first));
                int Find = 0;
                float DX_per = 0;
                if(mp[make_pair(i->first, i->second.first)]) continue;
                mp[make_pair(i->first, i->second.first)] = 1;
                sum++;
                if (Count) {
                    Find = 1;
                    DX_per = pow((it->second - i->second.second), 2);
                }
                SUMRANGE += Find;
                DX_sum += DX_per;

            }
            if(SUMRANGE == 0) {
                DX_error_AVE = 0;
                            
            }
            else {
                DX_error_AVE = DX_sum/pow((_Period * _Period),2);
                DX_error_AVE = DX_error_AVE/SUMRANGE;
            }

            cout<<"throughput: "<<NumofPacket / (1000 * ts_dif.count())<<endl<<"MSE: "<<DX_error_AVE<<endl;

            double rr = SUMRANGE * 1.0 / GroundTruth.Instance_report.size();
            double pr = SUMRANGE * 1.0 / sum;
            double f1_score = (pr + rr) > 0 ? 2 * (pr * rr) / (pr + rr) : 0;
            cout<<"group: "<<sum<<endl<<"RR: "<< rr <<endl<< "PR:"<< pr <<endl<<"F1 Score: "<< f1_score <<endl;

            
            saveResultToTxt("OO", memory_size, NumofPacket / (1000 * ts_dif.count()), DX_error_AVE, rr, pr, f1_score, "caida.dat");
        }

    }
     /**********  P S K E T C H  **********/
    {
        printf("sketch: PS\n");
        int hash_num = _SketchArray;
        int hash_size = memory_size * 1024 / ((_Period + 2) * (13) *  hash_num);
        multimap<string, pair<int,int>> Instance_report = {};
        PSketch<Item, uint32_t> PS[16] = {PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size),
        PSketch<Item, uint32_t>(hash_num, hash_size),PSketch<Item, uint32_t>(hash_num, hash_size)};
        auto start = std::chrono::high_resolution_clock::now();
        for(int I = 0; I < NumofPacket; I++){
            bool returned = 0;
            Item* e = &ItemVector[I];
            int window = e->Window;
            int p = window%(_Period + 2);
            if(!I||window!=ItemVector[I-1].Window)
                PS[p].New_LargeWindow();
            PS[p].NewWindow(window);
            // printf("%d\n",i);
            bool isnew = PS[p].Insert(e, KEY_LEN);
            
            bool IgnoreThisItem = false;
            int EX = 0, EX2 = 0;

            for(int j=2; j<_Period + 2;++j){
                uint32_t num = PS[(window + j)%(_Period+2)].Query(e, KEY_LEN);
                if(!num) IgnoreThisItem = true;
                EX += num;
                EX2 += num*num;
                
            }
            
            if (!IgnoreThisItem && EX2 * _Period - EX * EX < StableThreshold * _Period * _Period && EX >= FrequencyThreshold*_Period){
               int DX_cur = (EX2 * _Period - EX * EX);
                //LXD
                string ItemID_1 = ItemVector[I].ItemID;
                // cout<<ItemID_1<<" "<<window<<endl;
                Instance_report.insert(make_pair(ItemID_1,make_pair(window,DX_cur)));
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double,std::milli> ts_dif = end - start;
        // cout<<Instance_report.size()<<endl;

        {   //Evaluate
            int SUMRANGE = 0;
            float DX_sum = 0;
            float DX_error_AVE = 0;
            int sum = 0;
            map<pair<string, int>,bool>mp;
            for (auto i = Instance_report.begin(); i != Instance_report.end(); i++) {
                auto Count = GroundTruth.Instance_report.count(make_pair(i->first, i->second.first));
                auto it = GroundTruth.Instance_report.find(make_pair(i->first, i->second.first));
                int Find = 0;
                float DX_per = 0;
                if(mp[make_pair(i->first, i->second.first)]) continue;
                mp[make_pair(i->first, i->second.first)] = 1;
                sum++;
                if (Count) {
                    Find = 1;
                    DX_per = pow((it->second - i->second.second), 2);
                }
                SUMRANGE += Find;
                DX_sum += DX_per;

            }
            if(SUMRANGE == 0) {
                DX_error_AVE = 0;
                            
            }
            else {
                DX_error_AVE = DX_sum/pow((_Period * _Period),2);
                DX_error_AVE = DX_error_AVE/SUMRANGE;
            }

            cout<<"throughput: "<<NumofPacket / (1000 * ts_dif.count())<<endl<<"MSE: "<<DX_error_AVE<<endl;

            double rr = SUMRANGE * 1.0 / GroundTruth.Instance_report.size();
            double pr = SUMRANGE * 1.0 / sum;
            double f1_score = (pr + rr) > 0 ? 2 * (pr * rr) / (pr + rr) : 0;
            cout<<"group: "<<sum<<endl<<"RR: "<< rr <<endl<< "PR:"<< pr <<endl<<"F1 Score: "<< f1_score <<endl;
            
            saveResultToTxt("PS", memory_size, NumofPacket / (1000 * ts_dif.count()), DX_error_AVE, rr, pr, f1_score, "caida.dat");
        }

    }
     /**********  T I G H T S K E T C H  **********/
    {
        printf("sketch: TightSketch\n");
        int hash_num = _SketchArray;
        int hash_size = memory_size * 1024 / ((_Period + 2) * (13) *  hash_num);
        multimap<string, pair<int,int>> Instance_report = {};
        TightSketch<Item, uint32_t> TS[16] = {TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size),TightSketch<Item, uint32_t>(hash_num, hash_size)};

        auto start = std::chrono::high_resolution_clock::now();
        for(int I = 0; I < NumofPacket; I++){
            bool returned = 0;
            Item* e = &ItemVector[I];
            int window = e->Window;
            int p = window%(_Period + 2);
            if(!I||window!=ItemVector[I-1].Window)
                TS[p].New_LargeWindow();
            TS[p].NewWindow(window);
            // printf("%d\n",i);
            bool isnew = TS[p].Insert(e, KEY_LEN);
            
            bool IgnoreThisItem = false;
            int EX = 0, EX2 = 0;
            for(int j=2; j<_Period + 2;++j){
                uint32_t num = TS[(window + j)%(_Period+2)].Query(e, KEY_LEN);
                if(!num) IgnoreThisItem = true;
                EX += num;
                EX2 += num*num;
                
            }
            
            if (!IgnoreThisItem && EX2 * _Period - EX * EX < StableThreshold * _Period * _Period && EX >= FrequencyThreshold*_Period){
               int DX_cur = (EX2 * _Period - EX * EX);
                //LXD
                string ItemID_1 = ItemVector[I].ItemID;
                // cout<<ItemID_1<<" "<<window<<endl;
                Instance_report.insert(make_pair(ItemID_1,make_pair(window,DX_cur)));
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double,std::milli> ts_dif = end - start;
        // cout<<Instance_report.size()<<endl;

        {   //Evaluate
            int SUMRANGE = 0;
            float DX_sum = 0;
            float DX_error_AVE = 0;
            int sum = 0;
            map<pair<string, int>,bool>mp;
            for (auto i = Instance_report.begin(); i != Instance_report.end(); i++) {
                auto Count = GroundTruth.Instance_report.count(make_pair(i->first, i->second.first));
                auto it = GroundTruth.Instance_report.find(make_pair(i->first, i->second.first));
                int Find = 0;
                float DX_per = 0;
                if(mp[make_pair(i->first, i->second.first)]) continue;
                mp[make_pair(i->first, i->second.first)] = 1;
                sum++;
                if (Count) {
                    Find = 1;
                    DX_per = pow((it->second - i->second.second), 2);
                }
                SUMRANGE += Find;
                DX_sum += DX_per;

            }
            if(SUMRANGE == 0) {
                DX_error_AVE = 0;
                            
            }
            else {
                DX_error_AVE = DX_sum/pow((_Period * _Period),2);
                DX_error_AVE = DX_error_AVE/SUMRANGE;
            }

            cout<<"throughput: "<<NumofPacket / (1000 * ts_dif.count())<<endl<<"MSE: "<<DX_error_AVE<<endl;

            double rr = SUMRANGE * 1.0 / GroundTruth.Instance_report.size();
            double pr = SUMRANGE * 1.0 / sum;
            double f1_score = (pr + rr) > 0 ? 2 * (pr * rr) / (pr + rr) : 0;
            cout<<"group: "<<sum<<endl<<"RR: "<< rr <<endl<< "PR:"<< pr <<endl<<"F1 Score: "<< f1_score <<endl;
            
            saveResultToTxt("TS", memory_size, NumofPacket / (1000 * ts_dif.count()), DX_error_AVE, rr, pr, f1_score, "caida.dat");
        }

    }


}