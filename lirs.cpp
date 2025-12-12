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

#include "lirs.h"

LIRSCache::LIRSCache(int n) {
	csize = n;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	HIR_cap = (1 > 0.01*csize)?(1):(0.01*csize);
	LIR_cap = csize - HIR_cap;
	LIR_size = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 
	
	std::cout << "LIRS Algorithm is used" << std::endl;
	std::cout << "Cache size is: " << csize <<  std::endl;
}

LIRSCache::~LIRSCache() {
	csize = 0;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	HIR_cap = 0;
	LIR_cap = 0;
	LIR_size = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 
	accessType.clear(); 

	S.clear();
	Q.clear();
	S_map.clear();
	Q_map.clear();
}

void LIRSCache::refer(long long int x, std::string rwtype) {
	calls++;

	if(rwtype == "Read") {
		readHits++;
	} else {
		writeHits++;
		accessType[x] = "Write";
	}

	PageEntry &pe = table[x];

    /*------------------------------------------
        CASE 1: brand new page (MISS)
    -------------------------------------------*/
    if (!pe.isResident && !pe.inS)
    {
        pe.isResident = true;
        pe.isLIR = false;

        // Insert into S
        S.push_front(x);
        S_map[x] = S.begin();
        pe.inS = true;

        // Insert into Q (HIR resident)
        Q.push_front(x);
        Q_map[x] = Q.begin();

        evictFromQ();
        prune();
        return;
    }

    /*------------------------------------------
        CASE 2: LIR resident hit
    -------------------------------------------*/
    if (pe.isLIR && pe.isResident)
    {
        // Move to top of S
        if (pe.inS) {
            S.erase(S_map[x]);
        }
        S.push_front(x);
        S_map[x] = S.begin();
        pe.inS = true;

        prune();
        return;
    }

    /*------------------------------------------
        CASE 3: HIR resident hit → promote
    -------------------------------------------*/
    if (!pe.isLIR && pe.isResident)
    {
        // Remove from Q
        Q.erase(Q_map[x]);
        Q_map.erase(x);

        // Promote to LIR
        pe.isLIR = true;
        LIR_size++;

        // Move to top of S
        if (pe.inS) S.erase(S_map[x]);
        S.push_front(x);
        S_map[x] = S.begin();
        pe.inS = true;

        // Must demote bottom-most LIR
        demoteBottomLIR();

        prune();
        evictFromQ();
        return;
    }

    /*------------------------------------------
        CASE 4: HIR NONRESIDENT hit (ghost hit)
    -------------------------------------------*/
    if (!pe.isResident && pe.inS)
    {
        // Promote ghost to LIR
        pe.isResident = true;
        pe.isLIR = true;
        LIR_size++;

        // Move S entry to top
        S.erase(S_map[x]);
        S.push_front(x);
        S_map[x] = S.begin();
        pe.inS = true;

        // Add to Q then remove (LIR should not reside in Q)
        Q.push_front(x);
        Q_map[x] = Q.begin();
        Q.erase(Q_map[x]);
        Q_map.erase(x);

        // Demote lowest LIR
        demoteBottomLIR();

        prune();
        evictFromQ();
        return;
    }
}


void LIRSCache::display() {
	// print the cached key after program terminate 
	for (std::list<long long int>::iterator xi = S.begin(); xi != S.end(); xi++) {
		PageEntry &pe = table[*xi];
		if(pe.isResident) {
			std::cout << *xi << " ";
		}
	}
	std::cout << std::endl;
}

void LIRSCache::cachehits() {
	// print the number of total cache calls, hits, and data migration size
	//std::cout << "LRU Algorithm Summary " << std::endl;
	//std::cout << "the number of cache hits is: " << hits << std::endl;
	//std::cout << "the number of total calls is " << calls << std::endl;
    	//std::cout<<hits<<","<<calls<<","<<float(hits)/calls<< std::endl;
	//std::cout << "the data migration size into the optane is: " << ((double)migration) * 16 / 1024/ 1024 << "GB" << std::endl;
	std::cout<< "calls: " << calls << ", hits: " << hits << ", readHits: " << readHits << ", writeHits: " <<  writeHits << ", evictedDirtyPage: " << evictedDirtyPage << std::endl;


	std::ofstream result("ExperimentalResult.txt", std::ios_base::app);
	if (result.is_open()) { 
		result <<  "LIRS " << "CacheSize " << csize << " calls " << calls << " hits " << hits << " hitRatio " << float(hits)/calls << " readHits " << readHits << " readHitRatio " << float(readHits)/calls << " writeHits " << writeHits << " writeHitRatio " << float(writeHits)/calls << " evictedDirtyPage " << evictedDirtyPage << "\n" ;			
	}
	result.close();
}

void LIRSCache::refresh(){
	//when a new query is start, reset the "calls", "hits", and "migration" to zero
	calls = 0;
	hits = 0;
	migration = 0;
}

void LIRSCache::summary() {
	// print the number of total cache calls, hits, and data migration size
	std::cout << "the total number of cache hits is: " << total_hits << std::endl;
	std::cout << "the total number of total refered calls is " << total_calls << std::endl;
	std::cout << "the total data migration size into the optane is: " << ((double)total_migration) * 16 / 1024/ 1024 << "GB" << std::endl;

}

void LIRSCache::demoteBottomLIR()
{
    // scan from bottom
    for (auto rit = S.rbegin(); rit != S.rend(); ++rit) {
        long long k = *rit;
        PageEntry &pe = table[k];

        if (pe.isLIR) {
            // demote
            pe.isLIR = false;

            // Add to Q
            Q.push_front(k);
            Q_map[k] = Q.begin();

            LIR_size--;
            return;
        }
    }
}

void LIRSCache::evictFromQ()
{
    while ((int)Q.size() > HIR_cap) {
        long long victim = Q.back();
        Q.pop_back();
        Q_map.erase(victim);

		if(accessType[victim] == "Write")
			evictedDirtyPage++;

        PageEntry &pe = table[victim];
        pe.isResident = false;
    }
}

void LIRSCache::prune() {
    while (!S.empty()) {
        long long y = S.back();
        PageEntry &py = table[y];

        // If nonresident → prune it
        if (!py.isResident) {
            S.pop_back();
            py.inS = false;
        }
        else {
            // Stop when we reach any resident page (LIR or HIR)
            break;
        }
    }
}


/*
complie the code in Ubuntu
g++ -std=c++11 lru.cpp
*/
