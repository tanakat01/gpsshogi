/* discriminationInstance.h
 */
#ifndef _DISCRIMINATIONINSTANCE_H
#define _DISCRIMINATIONINSTANCE_H

#include "osl/misc/fixedCapacityVector.h"
#include "osl/stl/vector.h"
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
      Element(size_t i, int v) : id(i), val(v)
      {
      }
      /** 初期化しない constructor */
      Element() {}
    };
    /**
     * 判別関数学習用データ
     */
    struct DiscriminationInstance
    {
      /** 多変量解析での目標値. 通常の判別関数では 1/-1 */
      int value;
      /** 兄弟ノードの比較に充分な数 */
      FixedCapacityVector<Element, 159*2> data;
      void clear() { data.clear(); }
      void show();
    };

    /**
     * 1試合分
     *
     * 手数以上はうちきり
     */
    struct DiscriminationInstanceArray
      : public osl::vector<DiscriminationInstance>
    {
      typedef osl::vector<DiscriminationInstance> base_t;
      DiscriminationInstanceArray()
      {
	reserve(256);
      }
      void push_back(const DiscriminationInstance& e)
      {
	base_t::push_back(e);
      }
      /** 末尾にエントリを一つ増やして初期化する */
      void push_back()
      {
	base_t::push_back(DiscriminationInstance());
	base_t::back().data.clear();
      }
    };
  } // namespace ppair
}

#endif /* _DISCRIMINATIONINSTANCE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
