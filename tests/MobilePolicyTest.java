import com.eleeveon.hub.MobilePolicy;
import java.io.*;
import java.util.zip.*;
public class MobilePolicyTest {
    static void check(boolean value){if(!value)throw new AssertionError();}
    public static void main(String[] args)throws Exception {
        String[] vivo={"arm64-v8a","armeabi-v7a"};
        check(MobilePolicy.compatible("arm64",26,27,vivo));check(MobilePolicy.compatible("armv7",26,27,vivo));
        check(!MobilePolicy.compatible("arm64",28,27,vivo));check(!MobilePolicy.compatible("x86_64",26,27,vivo));check(!MobilePolicy.compatible("arm64",26,27,new String[]{"armeabi-v7a"}));
        check(MobilePolicy.https("https://publisher.example/catalog.json").getHost().equals("publisher.example"));
        for(String bad:new String[]{"http://example.org/a","https://u:p@example.org/a","https://example.org:123/a","https://example.org/a#x","https://example.org/a b","https://example.org/a\\b"}){try{MobilePolicy.https(bad);throw new AssertionError(bad);}catch(IllegalArgumentException ok){}}
        ByteArrayOutputStream out=new ByteArrayOutputStream();check(MobilePolicy.digestCopy(new ByteArrayInputStream("abc".getBytes()),out,3).equals("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));check(out.toString().equals("abc"));
        for(int n:new int[]{2,4})try{MobilePolicy.digestCopy(new ByteArrayInputStream("abc".getBytes()),new ByteArrayOutputStream(),n);throw new AssertionError();}catch(IOException ok){}
        File f=File.createTempFile("abi-test",".apk");try{try(ZipOutputStream z=new ZipOutputStream(new FileOutputStream(f))){z.putNextEntry(new ZipEntry("lib/arm64-v8a/libgame.so"));z.write(1);z.closeEntry();}check(MobilePolicy.containsAbi(f,"arm64"));check(!MobilePolicy.containsAbi(f,"armv7"));}finally{f.delete();}
        System.out.println("MobilePolicy tests passed");
    }
}
