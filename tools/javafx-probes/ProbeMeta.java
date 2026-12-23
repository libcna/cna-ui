import java.lang.reflect.*; import java.nio.file.*; import java.util.*; import java.net.*; import java.util.stream.*;
public class ProbeMeta { public static void main(String[] a) throws Exception {
  FileSystem fs=FileSystems.getFileSystem(URI.create("jrt:/")); 
  List<String> names=new ArrayList<>(); for(String j:System.getProperty("jdk.module.path").split(":")) if(j.endsWith(".jar")) try(var z=new java.util.zip.ZipFile(j)){z.stream().map(e->e.getName()).filter(n->n.startsWith("javafx/")&&n.endsWith(".class")&&!n.contains("Helper")).forEach(n->names.add(n.replace('/','.').replace(".class","")));}
  Collections.sort(names); for(String n:new TreeSet<>(names)) try{ Class<?> c=Class.forName(n,false,ProbeMeta.class.getClassLoader()); if(!Modifier.isPublic(c.getModifiers()))continue;
    javafx.beans.DefaultProperty d=c.getDeclaredAnnotation(javafx.beans.DefaultProperty.class); if(d!=null)System.out.println("DEFAULT "+n+" "+d.value());
    boolean noarg=false; for(var k:c.getConstructors()) if(k.getParameterCount()==0)noarg=true;
    if(!noarg&&!Modifier.isAbstract(c.getModifiers())) for(var k:c.getConstructors()){ StringBuilder s=new StringBuilder(); boolean all=k.getParameterCount()>0; for(var p:k.getParameters()){var q=p.getAnnotation(javafx.beans.NamedArg.class); if(q==null){all=false;break;} s.append(" ").append(p.getType().getSimpleName()).append(":").append(q.value()).append(q.defaultValue().isEmpty()?"":"="+q.defaultValue());} if(all)System.out.println("NAMED "+n+s);}
  }catch(Throwable t){} } }
