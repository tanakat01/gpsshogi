#include "editor.h"
#include "osl/record/opening/openingBook.h"
#include "osl/record/compactBoard.h"

#include <iostream>

int main(int argc, char **argv)
{
  if (argc != 3)
  {
    std::cerr << "Usage: " << argv[0] << " PLAIN-FILE DATABASE-FILE";
    return 1;
  }

  osl::record::opening::WeightedBook book(argv[1]);
  Editor editor(argv[2]);

  int nStates = book.getTotalState();
  for (int i = 0; i < nStates; i++)
  {
    State state(book.getBoard(i), book.getMoves(i));
    editor.addState(state);
  }

  return 0;
}
