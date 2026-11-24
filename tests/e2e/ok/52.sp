import ifj26.*

@main def main(): Unit =
  val names = List("a", "b", "c")
  print(names.toString)
  print("|")
  print(names(1))
  print("|")
  val more = names ++ List("d")
  print(more.toString)
