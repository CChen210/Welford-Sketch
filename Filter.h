#ifndef BENCH_FILTER_H
#define BENCH_FILTER_H

#include "bitset.h"
#include "Abstract.h"
#include "hash.h"

template<typename DATA_TYPE,typename COUNT_TYPE>
class Filter{
public:

    Filter(uint32_t _hash_num, uint32_t _length):
            hash_num(_hash_num), length(_length){
        counters = new COUNT_TYPE* [hash_num];
        bitsets = new BitSet* [hash_num];
        for(uint32_t i = 0;i < hash_num;++i){
            counters[i] = new COUNT_TYPE [length];
            bitsets[i] = new BitSet(length);
            memset(counters[i], 0, length * sizeof(COUNT_TYPE));
        }
    }

    ~Filter(){
        for(uint32_t i = 0;i < hash_num;++i){
            delete [] counters[i];
            delete bitsets[i];
        }
        delete [] counters;
        delete [] bitsets;
    }

    COUNT_TYPE Query(const DATA_TYPE *item, const int KEY_LEN){
        int ret = INT32_MAX;
        for(uint32_t i = 0;i < hash_num;++i){
            uint32_t pos = Hash::BOBHash32((uint8_t*)item->ItemID.c_str(), item->ItemID.length(), i) % length;
            ret = MIN(ret, counters[i][pos]);
        }
        return ret;
    }

    bool Insert(DATA_TYPE *item, const int KEY_LEN, COUNT_TYPE threshold){
        int pos[hash_num];
        int min = INT32_MAX;
        bool flag = false;

        for(uint32_t i = 0; i < hash_num; i++){
            pos[i] = Hash::BOBHash32((uint8_t*)item->ItemID.c_str(), item->ItemID.length(), i) % length;
            int cur = counters[i][pos[i]];
            min = MIN(cur, min);
            if(!bitsets[i]->Get(pos[i])) flag = true;
        }

        if(!flag) return true;

        if(min >= threshold) {
            for(int i = 0; i < hash_num; i++){
                bitsets[i]->Set(pos[i]);
            }
            return false;
        }

        for(int i = 0; i < hash_num; i++){
            if(counters[i][pos[i]] == min){
                counters[i][pos[i]] += (!bitsets[i]->SetNGet(pos[i]));
            }
        }
        return true;
    }

    void NewWindow(const COUNT_TYPE window){
        for(uint32_t i = 0;i < hash_num;++i){
            bitsets[i]->Clear();
        }
    }

    void reset(){
        for(uint32_t i = 0;i < hash_num;++i){
            bitsets[i]->Clear();
            memset(counters[i], 0, length * sizeof(COUNT_TYPE));
        }
    }

private:
    const uint32_t hash_num;
    const uint32_t length;

    BitSet** bitsets;
    COUNT_TYPE** counters;
};

#endif //BENCH_FILTER_H