#ifndef StandardAlgorithm_H
#define StandardAlgorithm_H

#include <bits/stdc++.h>
#include "MurmurHash.h"
#include "parm.h"
#include <vector>
#include <map>
#include <unordered_map>

using namespace std;


bool compare(const pair<string, pair<int, int>>& t1, const pair<string, pair<int, int>>& t2) {
	return t1.second.second - t1.second.first > t2.second.second - t2.second.first;
}

class StandardAlgorithm {

private:


	map<string, pair<int, int>> StableItemHashTable = {};//<ItemID,<start, end>>
	
	unordered_map<string, double> meanTable; 
	unordered_map<string, double> m2Table;   
	unordered_map<string, int> countTable;  
	unordered_map<string, int> valueTable;  
	int stable_len = 0;
	int current_window = -1;

public:
	vector<pair<string, pair<int, int>>> ReportBuffer = {};		
	

	multimap<string,pair<int, pair<int, int>>> TopKReport = {};
	
	multimap<pair<string, int>,int> Instance_report = {};

	void Insert(Item* e) {

		
		string ItemID = e->ItemID;
		if (e->Window != current_window) {
			if(current_window != -1){
				
				unordered_map<string, int> allStreams;
				
				
				for (const auto& value_entry : valueTable) {
					allStreams[value_entry.first] = value_entry.second;
				}
				
				
				for (const auto& count_entry : countTable) {
					if (allStreams.find(count_entry.first) == allStreams.end()) {
						allStreams[count_entry.first] = 0; 
					}
				}
				
				
				for (const auto& stream_entry : allStreams) {
					const string& streamID = stream_entry.first;
					int currentCount = stream_entry.second;
					
					
					if (currentCount == 0 && countTable.find(streamID) != countTable.end()) {
						
						meanTable.erase(streamID);
						m2Table.erase(streamID);
						countTable.erase(streamID);
						continue;
					}
					if (countTable.find(streamID) != countTable.end() && currentCount > meanTable[streamID] * VolatilityThreshold && currentCount * VolatilityThreshold < meanTable[streamID] ){
						meanTable.erase(streamID);
						countTable.erase(streamID);
						continue;

					}
					
					
					if (meanTable.find(streamID) == meanTable.end()) {
						
						meanTable[streamID] = 0.0;
						m2Table[streamID] = 0.0;
						countTable[streamID] = 1;
						double delta = currentCount - meanTable[streamID];
						meanTable[streamID] += delta / countTable[streamID];
						double delta2 = currentCount - meanTable[streamID];
						m2Table[streamID] += delta * delta2;
					} else {
						
						countTable[streamID]++;
						double delta = currentCount - meanTable[streamID];
						meanTable[streamID] += delta / countTable[streamID];
						double delta2 = currentCount - meanTable[streamID];
						m2Table[streamID] += delta * delta2;
					}

					
					if (countTable[streamID] >= _Period) {
						
						double variance = m2Table[streamID] / countTable[streamID];
						
						
						if (variance < StableThreshold && meanTable[streamID] >= FrequencyThreshold) {
							
							if (StableItemHashTable.find(streamID) == StableItemHashTable.end()) {
								
								StableItemHashTable[streamID].first = current_window;
								StableItemHashTable[streamID].second = current_window;
								Instance_report.insert(make_pair(make_pair(streamID,current_window),variance));
								
							} else if (StableItemHashTable[streamID].second != current_window - 1) {
								
								if (StableItemHashTable[streamID].second - StableItemHashTable[streamID].first >= SmoothThreshold) {
									stable_len = StableItemHashTable[streamID].second - StableItemHashTable[streamID].first;
									ReportBuffer.push_back(make_pair(streamID, StableItemHashTable[streamID]));
								}
								StableItemHashTable[streamID].first = current_window;
								StableItemHashTable[streamID].second = current_window;
							} else {
								
								StableItemHashTable[streamID].second = current_window;
								Instance_report.insert(make_pair(make_pair(streamID,current_window),variance));
								
							}
						} else {
							meanTable.erase(streamID);
							m2Table.erase(streamID);
							countTable.erase(streamID);
						}
					}
				}
		}
		valueTable.clear();
		current_window = e->Window;
		}
		
		if (valueTable.find(ItemID) == valueTable.end()) {
			valueTable[ItemID] = 0;
		}
		valueTable[ItemID]++;
		
		if (countTable.find(ItemID) == countTable.end()) {
			countTable[ItemID] = 0;
		}
		
	}

	void Flush() {
		for (auto i = StableItemHashTable.begin(); i != StableItemHashTable.end(); i++)
			if ((i->second.second) - (i->second.first) > SmoothThreshold){//
				stable_len = i->second.second - i->second.first;//
				
				ReportBuffer.push_back(make_pair(i->first, i->second));
			}

	}
	
};
#endif