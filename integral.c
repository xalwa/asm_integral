#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <math.h>

extern double func1(double x);
extern double func2(double x);
extern double func3(double x);



static double eps = 0.000001;

static unsigned root_iterations = 0; 

typedef double afunc(double);

double root(afunc *f, afunc *g, double a, double b, double eps1);

double root(afunc *f, afunc *g, double a, double b, double eps1)
{
   double l_val = f(a) - g(a);
   double r_val = f(b) - g(b);
   printf("%lf %lf\n", l_val, r_val);
   if (l_val * r_val > 0)
   {
      printf("Sign of functions is same!\n");
      return 0;
   }
   while (b - a > eps1)
   {
      root_iterations++;
      double mid = (a + b) / 2;
      double mid_val = f(mid) - g(mid);
      if (l_val > 0)
      {
         if (mid_val < 0)
         {
            r_val = mid_val;
            b = mid;
         }
         else 
         {
            l_val = mid_val;
            a = mid;
         }
      }
      else 
      {
         if (mid_val > 0)
         {
            r_val = mid_val;
            b = mid;
         }
         else 
         {
            l_val = mid_val;
            a = mid;
         }
      }
   }
   return a;
}

int main(int argc, char* argv[]) {
   
   return 0;
}
