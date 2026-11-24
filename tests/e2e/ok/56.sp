import ifj26.*

@main def main(): Unit =
  val e: List[Int] = List()
  val a = e ++ List(1, 2)
  val b = a ++ e
  print(a.toString)
  print("|")
  print(b.toString)
