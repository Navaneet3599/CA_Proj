/* 
We can use stl container list as a double
ended queue to store the cache keys, with
the descending time of reference from front
to back and a set container to check presence
of a key. But to fetch the address of the key
in the list using find(), it takes O(N) time.
This can be optimized by storing a reference
(iterator) to each key in a hash map. 
*/
//#include <bits/stdc++.h>
#include <string.h>
#include <list>
#include <queue>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <ctime>

//using namespace std;

#ifndef _lirs_H
#define _lirs_H

struct PageEntry {
	bool isLIR;
	bool isResident;
	bool inS;
};

class LIRSCache
{
	//Store the recency order
	std::list<long long int> S;
	std::list<long long int> Q;

	// store references of key in cache
	// note: using std::unordered_map to decrease average search time to O(1) 
	// std::unordered_map is implemented as Hash Table
	std::unordered_map<long long int, std::list<long long int>::iterator> S_map;
	std::unordered_map<long long int, std::list<long long int>::iterator> Q_map;

	int csize; //maximum capacity of cache 

	// Page table entries
	std::unordered_map<long long int, PageEntry> table;

	// record read-write type of cached page
	std::unordered_map<long long int, std::string> accessType; 
	
	// size of LIR and HIR
	int LIR_cap, HIR_cap;
	int LIR_size;


	//count cache hits
	long long int calls, total_calls;
	long long int hits, total_hits;

	long long int readHits; 
	long long int writeHits; 
	long long int evictedDirtyPage; 


	long long int migration, total_migration;

public:
	LIRSCache(int);
	~LIRSCache();
	void refer(long long int, std::string);
	void display();

	// summary results
	void cachehits();

	void refresh();
	void summary();

	void prune();
	void evictFromQ();
	void demoteBottomLIR();

};
#endif
