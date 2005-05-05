#ifndef _NTESUKI_VIEWER_H
#define _NTESUKI_VIEWER_H
#include "boardAndListTabChild.h"
#include "moveTree.h"

#include "osl/ntesuki/pdNtesukiTable.h"
#include "osl/ntesuki/ntesukiSearcher.h"

class NtesukiMoveItem;

class NtesukiMoveViewer : public MoveTree
{
public:
  NtesukiMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~NtesukiMoveViewer();
  bool analyze(const osl::state::SimpleState &state);
  int node_limit, read_limit, ntesuki_limit;
private:
  typedef osl::ntesuki::NtesukiSearcher searcher_t;

  void addItem(NtesukiMoveItem *parent,
	       const osl::ntesuki::PdNtesukiTable& table,
	       osl::hash::HashKey key);
};

class NtesukiViewer : public BoardAndListTabChild
{
public:
  NtesukiViewer(QWidget *parent = 0, const char *name = 0);
  bool analyze(const osl::state::SimpleState &state);
};
#endif // _NTESUKI_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
