/* discriminationInstance.h
 */
#ifndef _DISCRIMINATIONINSTANCE_H
#define _DISCRIMINATIONINSTANCE_H

#include "osl/fixedCapacityVector.h"
#include <vector>
namespace osl
{
  namespace ppair
  {
    struct Element
    {
      /** 関係ID */
      size_t id;
      /** 値 (0/1 または progress) */
      int val;
      explicit Element(size_t i=0, int v=0) : id(i), val(v)
      {
      }
    };
    /**
     * 判別関数学習用データ
     */
    struct DiscriminationInstance
    {
      /** 多変量解析での目標値. 通常の判別関数では 1/-1 */
      int value;
      FixedCapacityVector<Element, 159> data;
      void clear() { data.clear(); }
      void show();
    };

    /**
     * 1試合分
     *
     * 手数以上はうちきり
     */
    struct DiscriminationInstanceArray
      : public FixedCapacityVector<DiscriminationInstance,256>
    {
      typedef FixedCapacityVector<DiscriminationInstance,256> base_t;
      void push_back(DiscriminationInstance e)
      {
	base_t::push_back(e);
      }
      /** 末尾にエントリを一つ増やして初期化する */
      void push_back()
      {
	assert(size() < capacity());
	++index;
	operator[](size()-1).clear();
      }
    };
  } // namespace ppair
}

#endif /* _DISCRIMINATIONINSTANCE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
