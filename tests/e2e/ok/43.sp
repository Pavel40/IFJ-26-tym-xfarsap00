import ifj26.*

@main def main(): Unit =
  val x = 0
  val s = if x < 0 then "neg" else if x == 0 then "zero" else "pos"
  print(s)
