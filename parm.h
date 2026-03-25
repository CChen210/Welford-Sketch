#ifndef parm_H
#define parm_H
#include <bits/stdc++.h>
#include "MurmurHash.h"

#define Min(a,b) 	((a) < (b) ? (a) : (b))

#define Max(a,b) 	((a) > (b) ? (a) : (b))

#ifndef INT_MAX
#define INT_MAX				((1<<30)-1)
#endif

//#define BloomFilterSize		(0x40000)	//In bits.

#define StableThreshold		(25)	//If an item X satisfies DX < StableThreshold, we say the item is stable.

#define SmoothThreshold		(0x01)  //If an item X appears is recognized as stable more than SmoothThreshold times 
//continuously, we say the item is smooth.

#define ElementPerBucket	(0x04)	//In general, we have 4 elements per bucket. That is, we can hold at most 4 items
									//if they maps to the same bucket in HeavyHitter.
#define VolatilityThreshold		(1.5)
#define FrequencyThreshold		(40)	//If an item X satisfies frequency > FrequencyThreshold, we say the item is frequent.


struct Item {	//An Item is a unit in data set. It contains the item's ID and its coming window.

	std::string ItemID;

	int Window = 0;
};

struct StableElement {		//Like Unbiased Space Saving. We use the StableElement to save the current stable item.

	int StartStableTime = 0;	//To save the first time the item is stable.

	int RecentStableTime = 0;	//To save the last time the item is stable.

	std::string ItemID = "";	//To save the item itself.


};


struct  SteadyLayerBucket{
        std::string flow_id; //the unique identifier of the flow
        int Ccur;  //the frequency of the flow in the previous time window
        int tstart;  //the window index when the flow was first insertedinto this bucket
        double mean;    //  the window index when the flow was first insertedinto this bucket 
        double m2;    //    the running sum of squared differences from the mean, used for incremental variance computation 
        
};
struct  CountLayerBucket{
       uint64_t fingerprint;  //the unique identifier of the flow;
       int count;  //the frequency of the flow in the previous time window
        
};


const int _SketchArray = 0x2; // the number of array in RollingSKetch

const int _Period = 14;// We define an item is a steady item must be uninterrupted in previous _period time winddows
int dc = 3;

const int  _FilterArray = 0x2; // the number of array in SteadyFilter
int dx = 3; // the number of layers in countlayer and steadylayer
int   _HashSeed = 0x100;// hashseed in murmurhash

const float prop = 0.2; // the proportion of steadyfilter space in all memory size 

int memory_size = 128; // the memory occupied by steadyfilter and rollingsketch







#endif