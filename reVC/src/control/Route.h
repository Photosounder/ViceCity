#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPathNode CPathNode;
#endif // rouz edit (Claude)

//+ rouz edit (ChatGPT)
struct CPathNode;

typedef struct CRoute {
	struct CPathNode *m_node[8];
} CRoute;
//- rouz edit (ChatGPT)
