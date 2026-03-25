#ifndef OUR_SOLUTION_H
#define OUR_SOLUTION_H

#include <bits/stdc++.h>
#include "MurmurHash.h"
#include "parm.h"
#include <cstdio>
#include <vector>
#include <map>
#include <unordered_map>
#include <climits>  // 用于INT_MAX
#include <string>
using namespace std;


class Our_Solution {
private:
    int current_window;
    int memory_size;
    int p; 
    int ft;
    int d;
    int m;
    int x;
    int y;
    int S;
    int L;
    int t;
    unsigned hash_seed;
    vector<uint32_t> hash_seeds;
    CountLayerBucket** count_layer;
    SteadyLayerBucket** steady_layer;
    
    
    string ItemID_2;
    int stable_len;
    

    
    
    static bool compare(const pair<string, pair<int, int>>& a, const pair<string, pair<int, int>>& b) { 
        return (a.second.second - a.second.first) > (b.second.second - b.second.first);
    }
    
public:
    vector<pair<string,  pair<int, int>>> ReportBuffer = {};        
	multimap<string, pair<int, pair<int, int>>> TopKReport = {};
    multimap<string, pair<int,int>> Instance_report = {};
    
    Our_Solution(int _memory_size, int _p = _Period, int _ft = FrequencyThreshold, unsigned _hash_seed = _HashSeed) {
        memory_size=_memory_size;
        p=_p; 
        ft=_ft;
        hash_seed=_hash_seed;
        current_window = -1;
        t=-1;
        stable_len = 0;
        
        
        
        hash_seeds.resize(5); 
        for (int i = 0; i < 5; ++i) {
            hash_seeds[i] = hash_seed + i;
        }
        d = dc; 
        m = 0.3 * memory_size * 1024 / (d * 8);
        count_layer = new CountLayerBucket*[d];
        for(int i=0;i<d;i++){
            count_layer[i]=new CountLayerBucket[m];
        }
        for(int i=0;i<d;i++){
            for(int j=0;j<m;j++){
                count_layer[i][j].fingerprint=-1;
                count_layer[i][j].count=0;
            }
        }
        
        
        x = dx; 
        y = memory_size *1024* 0.7 / (x * 21); 
        printf("d:%d, m: %d\n", d, m);
        steady_layer = new SteadyLayerBucket*[x];
        for(int i=0;i<x;i++){
            steady_layer[i]=new SteadyLayerBucket[y];
        }
        for(int i=0;i<x;i++){
            for(int j=0;j<y;j++){
                steady_layer[i][j].flow_id="";
                steady_layer[i][j].Ccur=0;
                steady_layer[i][j].tstart=-1;
                steady_layer[i][j].mean=0;
                steady_layer[i][j].m2=0;
                
            }
        }
        printf("x: %d, y: %d\n", x, y);
       
        

    }
    void Insert(Item* e) {
        
        string ItemID = e->ItemID;
        t = e->Window;
        bool flow_exists_in_outbreak = false;
        // Check if the time window is switched
        if (t != current_window) {
            // Time window switching, call update function
            
            if(t != 0){   
                
                update_steady_layer(t);
            }
            
            for(int i=0;i<d;i++){
                for(int j=0;j<m;j++){
                    count_layer[i][j].fingerprint=-1;
                    count_layer[i][j].count=0;
                }
            }
            current_window = t;
            
        }
        // First, check if the flow already exists in the steady_1ayer
        for (int i = 0; i < x; ++i) {
            uint64_t hash_value = MurmurHash64B(ItemID.c_str(), ItemID.length(), hash_seeds[i]);
            int bucket_index = hash_value % y;
            if (steady_layer[i][bucket_index].flow_id == ItemID) {
                
                steady_layer[i][bucket_index].Ccur++;
                flow_exists_in_outbreak = true;
            }
        }
        //Insert into count_1ayer
        int min_count = INT_MAX;
        int min_index = -1;
        int min_buc_index = -1;
        int sig = 0;
        if (!flow_exists_in_outbreak) {
            for (int i = 0; i < d; ++i) {
                // Calculate bucket index using hash function
                uint64_t hash_value = MurmurHash64B(ItemID.c_str(), ItemID.length(), hash_seeds[i]);
                int bucket_index = hash_value % m;
                uint64_t fingerprint = hash_value;
                
                if (count_layer[i][bucket_index].fingerprint == -1 && count_layer[i][bucket_index].count == 0) {
                    // Initialize counters and fingerprints
                    count_layer[i][bucket_index].fingerprint = fingerprint;
                    count_layer[i][bucket_index].count = 1;
                    break;
                }
                else if (count_layer[i][bucket_index].fingerprint == fingerprint) {
                    
                    count_layer[i][bucket_index].count++;
                    
                    // Check if the current count value is greater than the frequency threshold FT
                    int current_count = count_layer[i][bucket_index].count;
                    if (current_count > ft) {
                        //插入到steady_layer
                        vector<pair<int, int>> row_positions;
                        int max_v = 0;
                        pair<int, int> max_pos = {-1, -1};
                        bool inserted = false;
                        
                        // Traverse each row and check for the existence of the stream or empty slot
                        for (int row_idx = 0; row_idx < x; ++row_idx) { 
                            uint64_t hash_value_steady = MurmurHash64B(ItemID.c_str(), ItemID.length(), hash_seeds[row_idx]);
                            int bucket_index_steady = hash_value_steady % y;
                            
                            row_positions.emplace_back(row_idx, bucket_index_steady);
                            
                            // Check if the flow already exists
                            if (steady_layer[row_idx][bucket_index_steady].flow_id == ItemID) {
                                // Stream already exists, update count
                                steady_layer[row_idx][bucket_index_steady].Ccur += current_count;
                                inserted = true;
                                break;
                            }
                            // If it is an empty slot, insert it directly
                            else if (steady_layer[row_idx][bucket_index_steady].flow_id.empty()) {
                                steady_layer[row_idx][bucket_index_steady].flow_id = ItemID;
                                steady_layer[row_idx][bucket_index_steady].Ccur = current_count;
                                steady_layer[row_idx][bucket_index_steady].tstart = current_window;
                                steady_layer[row_idx][bucket_index_steady].mean = 0.0;
                                steady_layer[row_idx][bucket_index_steady].m2 = 0.0;
                                
                                inserted = true;
                                break;
                            }
                            else {
                                
                                int current_v = static_cast<int>(steady_layer[row_idx][bucket_index_steady].m2);
                                if (current_v > max_v) {
                                    max_v = current_v;
                                    max_pos = {row_idx, bucket_index_steady};
                                }
                            }
                        }
                        
                        // If there are no empty slots in the corresponding positions of all rows, execute the replacement strategy
                        // Implement replacement strategy
                        if (max_pos.first != -1) {
                            
                            steady_layer[max_pos.first][max_pos.second].flow_id = ItemID;
                            steady_layer[max_pos.first][max_pos.second].Ccur = current_count;
                            steady_layer[max_pos.first][max_pos.second].tstart = current_window;
                            steady_layer[max_pos.first][max_pos.second].mean = 0.0;
                            steady_layer[max_pos.first][max_pos.second].m2 = 0.0;
                            
                        }
                    }
                    break;
                }
                else {
                    sig++;
                    if (count_layer[i][bucket_index].count < min_count) {
                        min_count = count_layer[i][bucket_index].count;
                        min_index = i;
                        min_buc_index = bucket_index;
                    }
                }
            }
            if (sig == d) {
                count_layer[min_index][min_buc_index].count--;
                if (count_layer[min_index][min_buc_index].count == 0) {
                    uint64_t hash_value = MurmurHash64B(ItemID.c_str(), ItemID.length(), hash_seeds[min_index]);
                    count_layer[min_index][min_buc_index].fingerprint = hash_value;
                    count_layer[min_index][min_buc_index].count = 1;
                }
            }
        }


    }
    void update_steady_layer(int current_time) {
        
        for (int i = 0; i < x; ++i) {
            for (int j = 0; j < y; ++j) {
                SteadyLayerBucket& bucket = steady_layer[i][j]; 
                
                if (bucket.flow_id.empty()) {
                    
                    continue;
                }
                if (!bucket.flow_id.empty() && bucket.tstart != -1 ) {
                    if(bucket.Ccur == 0) {
                        
                        bucket.flow_id = "";
                        bucket.tstart = -1;
                        bucket.mean = 0.0;
                        bucket.m2 = 0.0;
                        continue;
                    }
                    if (bucket.Ccur > bucket.mean * VolatilityThreshold && bucket.Ccur * VolatilityThreshold < bucket.mean) {
                        bucket.flow_id = "";
                        bucket.tstart = -1;
                        bucket.mean = 0.0;
                        bucket.m2 = 0.0;
                        continue;
                    }

                    int time_diff = current_time - bucket.tstart;
                    double delta = bucket.Ccur - bucket.mean;
                    bucket.mean += delta / time_diff;
                    double delta2 = bucket.Ccur - bucket.mean;
                    bucket.m2 += delta * delta2;
                    
                    if (time_diff >= _Period) {
                        double variance = bucket.m2 / time_diff;
                        // Check if it meets the characteristics of steady heavy flow
                        if (variance < StableThreshold && bucket.mean >= FrequencyThreshold) {
                            ReportBuffer.push_back(make_pair(bucket.flow_id,make_pair(current_time,variance)));	
                            
                        }
                        else{
                            bucket.flow_id.clear();
                            bucket.Ccur = 0;
                            bucket.tstart = -1;
                            bucket.mean = 0.0;
                            bucket.m2 = 0.0;
                            
                        }
                        
                    }
                }
            
                
            }
        }
        for (int i = 0; i < x; ++i) {
            for (int j = 0; j < y; ++j) {
                if (!steady_layer[i][j].flow_id.empty()) {
                    steady_layer[i][j].Ccur = 0;
                }
            }
        }
    }
  
    map<pair<string, int>,bool>mp;
	void flush(){
		for (auto i= ReportBuffer.begin(); i != ReportBuffer.end();i++){
			
			if(mp[make_pair(i->first, i->second.first)])
				continue;
			mp[make_pair(i->first, i->second.first)]=1;
			
			Instance_report.insert(make_pair(i->first,make_pair(i->second.first, i->second.second)));
            
            
		}
        
	}
   

    ~Our_Solution() {
        
        if (count_layer != nullptr) {
            for(int i=0; i<d; i++) {
                if (count_layer[i] != nullptr) {
                    delete[] count_layer[i];
                }
            }
            delete[] count_layer;
        }
        
        
        if (steady_layer != nullptr) {
            for(int i=0; i<x; i++) {
                if (steady_layer[i] != nullptr) {
                    delete[] steady_layer[i];
                }
            }
            delete[] steady_layer;
        }
        
    }
};
#endif 
