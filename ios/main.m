#import <UIKit/UIKit.h>
#import "FWGameView.h"

@interface FWController : UIViewController @end
@implementation FWController
- (void)loadView { self.view = [[[FWGameView alloc] initWithFrame:[UIScreen mainScreen].bounds] autorelease]; }
- (BOOL)shouldAutorotate { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }
- (BOOL)shouldAutorotateToInterfaceOrientation:(UIInterfaceOrientation)o { return UIInterfaceOrientationIsLandscape(o); }
- (void)didReceiveMemoryWarning { [(FWGameView *)self.view memoryWarning]; [super didReceiveMemoryWarning]; }
@end

@interface FWDelegate : UIResponder <UIApplicationDelegate>
@property (nonatomic, retain) UIWindow *window;
@end
@implementation FWDelegate
- (BOOL)application:(UIApplication *)a didFinishLaunchingWithOptions:(NSDictionary *)o {
    self.window = [[[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds] autorelease];
    self.window.rootViewController = [[[FWController alloc] init] autorelease];
    [self.window makeKeyAndVisible];
    [a setIdleTimerDisabled:YES];
    [(FWGameView *)self.window.rootViewController.view start];
    return YES;
}
- (void)applicationWillResignActive:(UIApplication *)a { [(FWGameView *)self.window.rootViewController.view stop]; }
- (void)applicationDidBecomeActive:(UIApplication *)a { [(FWGameView *)self.window.rootViewController.view start]; }
@end

int main(int argc, char *argv[]) { @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass([FWDelegate class])); } }
