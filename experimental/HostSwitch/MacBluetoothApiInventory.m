#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    @autoreleasepool {
        const char *names[]={"CBController","CBDevice","IOBluetoothDevice","BluetoothDevice"};
        for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++) {
            Class cls=objc_getClass(names[i]);
            printf("CLASS %s available=%d\n",names[i],cls!=Nil);
            if(!cls)continue;
            for(int meta=0;meta<2;meta++) {
                unsigned count=0;Method *methods=class_copyMethodList(meta?object_getClass(cls):cls,&count);
                for(unsigned n=0;n<count;n++) {
                    const char *selector=sel_getName(method_getName(methods[n]));
                    if(strcasestr(selector,"forget")||strcasestr(selector,"remove")||strcasestr(selector,"disconnect")||strcasestr(selector,"hid")||strcasestr(selector,"unplug")||strcasestr(selector,"devices")||strcasestr(selector,"address")||strcasestr(selector,"activate")||strcasestr(selector,"identifier")||strcasestr(selector,"pair")||strcasestr(selector,"l2cap")||strcasestr(selector,"channel"))
                        printf("METHOD %s %c %s %s\n",names[i],meta?'+':'-',selector,method_getTypeEncoding(methods[n]));
                }
                free(methods);
            }
        }
    }
    return 0;
}
