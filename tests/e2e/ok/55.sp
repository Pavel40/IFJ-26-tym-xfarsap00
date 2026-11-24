import ifj26.*

@main def main(): Unit =
  val a = List.range(1, 4)
  val b = List.range(4, 9, 2)
  val all = a ++ b
  for x <- all do print(x)
  print("|")
  print(all.toString)
  print("|")
  print((1 to 5).toList.toString)
