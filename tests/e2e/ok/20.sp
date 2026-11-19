import ifj26.*

@main def main(): Unit =
  val a = "abc"
  val b = "abd"
  if a < b then
    print("lt")
  else
    print("ge")
  print("|")
  if a == "abc" then
    print("eq")
  else
    print("ne")
  print("|")
  if b <= a then
    print("le")
  else
    print("gt")
