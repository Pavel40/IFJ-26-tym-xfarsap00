import ifj26.*

def second(xs: List[Int]): Int = xs(1)
def rest(xs: List[Int]): List[Int] = xs.tail

@main def main(): Unit =
  val lst = List(10, 20, 30)
  val r = rest(lst)
  print(second(lst))
  print("|")
  print(r.toString)
