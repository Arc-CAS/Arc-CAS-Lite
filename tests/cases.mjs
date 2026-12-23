import {readFileSync} from 'node:fs';

function entries(name){
  return readFileSync(new URL('../firmware/data/'+name+'.inc',import.meta.url),'utf8').trim()
    .split(/\r?\n/).map(row=>JSON.parse('['+row.trim().slice(1,-2)+']'));
}
export const tasks=entries('tasks').map(([group,name,label,hint,fields,example])=>{
  const args=example.split('|');
  const source=name==='system'?'solve(['+args.slice(0,2)+'],['+args.slice(2)+'])':name+'('+args+')';
  return {group,name,label,hint,fields,example,args,source};
});
export const constants=entries('constants');
// Expected algebraic forms at the pinned Giac version. Other test groups
// check identities, boundary conditions and families of changed parameters.
export const expected=[
  'x+1','(x-3)*(x-2)','x^3+6*x^2+12*x+8','10','(a+b)*x+3','(2*x+1)/(x^2+x)','x-2',
  '1/2/(x-1)-1/2/(x+1)','1','2*cos(x)*sin(x)','(-sqrt(2)+2)/2',
  '[2,3]','[[3,2]]','[((x>-3) and (x<3))]',/^0\.73908513321516064165531/,'c_0*cos(x)+c_1*sin(x)',
  '3*exp(2*x)','sin(x)',
  '3*x^2+2','-sin(x)','2*x*y','-cos(x)','2','1','-inf','inf','385','720',
  '1+x+1/2*x^2+1/6*x^3+1/24*x^4+1/120*x^5','[2*x,2*y]','[[y,x],[cos(x),0]]','[[2,1],[1,6]]',
  '1/(s^2+1)','sin(t)',
  '-2','[[-2,1],[3/2,-1/2]]','[[1,3],[2,4]]','1','[3,-1]','[[1,0,-1],[0,1,2]]',
  '5','5','[[1,0,0],[0,1,0],[0,0,1]]','32','[0,0,1]',
  '2*sqrt(2)','3','3','3','3','exp(2)','piecewise(0>x,-x,x)','sqrt(3)/2','1/2','sqrt(3)','pi/6',
  '1/3*pi','atan(1/2)','sinh(1/2)','cosh(1/2)','tanh(1/2)','ln(1/2+2*sqrt(5)/4)',
  'ln(2+sqrt(3))','ln(3)/2',
  '120','6','36','2','120','720','3','3','2','sqrt(2)',/^3\.1415926535897932384626/,'3','4','2','3','2-3*i','pi/4'
];
