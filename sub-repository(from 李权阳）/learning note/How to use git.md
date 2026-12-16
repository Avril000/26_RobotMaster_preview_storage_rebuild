# 初始化
1. 找到文件夹
     `cd "E:\vs code\markdown"`
     >注意文件地址需要用引号
    1. 初始化，创建git文件
    `git init`

# 功能性代码
1. 查看文件状态
    `git status`
    2. 保存用户名称和邮箱（注意空格）
    `git config --global user.name "quinard"`
    `git config --global user.email "3456132699@qq.com"`
    用此查看是否成功
    `git config --global --list`   
    3. 查看远程仓库所有分支   
    `git branch -r`

1. 清屏
    `clear`
2. ### 查看本地仓库（指文件夹），对应哪个GitHub的远程仓库
  `git remote -v`  
  `--verbose` 的简写，verbose = **详细模式、输出更多信息**  
3. ### 命令行中创建分支  (以创建fenzhi111为例)
`git switch -c fenzhi111`这个是创建并且切换到对应分支，-c是create  
`git switch fenzhi111`这是切换到对应分支
`git switch main`切换回主干分支  (不加origin，因为switch其后加本地分支名字)  
`git push -u origin fenzhi111`把分支推送到远端仓库  （加origin，因为要标注推送到哪个仓库）  
4. ### 把GitHub界面的仓库fork到本地  
- 先fork,fork后仓库名称第一部分就变成你的账号名了  
- 再复制SSH密钥（以git@github.com:3456132699/12.26-test.git为例）
`git clone git@github.com:3456132699/12.26-test.git`
>> 1. 自动创建远程别名 **origin**，指向你克隆的那个仓库地址
>> 2. **自动给本地 main 绑定上游：origin/main**
5. ### 如何绑定上游分支
`git push -u origin fenzhi1111`第一次创建分支的时候自动绑定
`-u` = `--set-upstream`



# 保存到git
1. 进入缓存区(以test.md为例)
    `git add test.md`  
    >>注意，一定要输入文件名+后缀，文本文件是.txt；word文档是docx,不是doc
2. 进入到commit历史
    `git commit -m "此处可以添加每一个commit的说明"`
    >此代码是把暂存区所有的代码都提交
    >>添加多行说明的方法：不打右引号直接回车，在系统自动冒出的>后输入第二行，再打右引号   
    >>注意：commit只是提交到本地仓库（无论是不是fork），后面还要push才能同步到远程仓库  
3. 查看commit历史
    `git log`

# 推送到远端仓库
1. `git push`：**只在当前本地分支已经绑定好上游分支的时候才能用**
2. `git push origin main`
- 明确指定两件事：远程别名是 `origin`，目标远程分支是 `main`
- 不管你现在本地在哪个分支、有没有绑定上游，这条命令的意思是：
**把【你当前所在本地分支】的提交，推送到 `origin` 仓库的 `main` 分支**

# 多人协作模式  
1. 添加上游仓库  
`git remote add upstream https://github.com/Avril000/26_RobotMaster_preview_storage_rebuild.git`












# 三种回滚操作
1. 在工作区
     - **status回车后的含义**
      staged在暂存区内
    not staged尚未暂存，还在工作区 
    nothing to commit, working tree clean说明没有修改
 - 查看修改内容
   `git diff`
   |按键|功能|
   |:---:|:----:|
   |j|下移|
   |k|上移|
   |f|下翻页|
   |g|上翻页|
   |**q**|==退出此页面==|
  
- 撤销修改
  `git restore test.md`
  `git resore .`
  > .表示回滚一整个目录
2. 在暂存区
   - `git restore --staged .`
 >.的意思是把整个目录都选上
 >这只是撤销暂存当前的预览界面（工作区）做出的修改仍然存在
3. 在commit历史区
    -`git reset --hard HEAD~1`
    >HEAD表示最新的commit，HEAD~1则是其下一个，那么这个代码表示把HEAD的位置往下变成HEAD~1，所以原来最新的文件就消失了

    ![pnU2OVU.jpg](https://s41.ax1x.com/2026/10/11/pnU2OVU.jpg)


# 忽略文件
 `vim .gitignore`
 >回车后会出现一个特殊页面，要先点i才能打字，在里面输入文件名（注意要加后缀），就能忽略文件，让git不管他了。
  >在点击Esc,点:wq,回车，就能保存退出
  >应该把.gitignore也提交到commit区

# 如何使用GitHub
1. 配置ssh key
     `ssh-keygen -t ed25519 -C "mark.3456132699@qq.com"`
     >接下来全点回车，存储位置默认，密码不用设置
2. 显示公钥
    `cat ~/.ssh/id_ed25519.pub`
    把显示的公钥添加到GitHub即可
3. 检测是否生效
    `ssh -T git@github.com`这是尝试连接
    >连接成功后，点yes回车

# 创建GitHub仓库
 - 上传文件
 `git push`
  >可以把commit历史区的文件全部同步推送到GitHub上
- 下载文件
  `git clone git@github.com:3456132699/quinard-s-repository.git 哈哈哈哈`
  >那一大长串是从GitHub仓库code——ssh复制下来的，空一格加文件夹的名称

# GitHub使用
### 快捷键
/ 搜索   
t 定位到文件搜索   
l 跳转行数


### git pull
把远端仓库的文件拉到本地
`git pull` **拉的是：当前你所在分支，对应的远程同名分支**


# 概念与原理
1. SSH:（Secure Shell，安全外壳协议）  
**是你本地电脑和 GitHub 仓库之间的一种加密身份认证方式**

 **私钥**：留在你自己电脑，绝对不能发给别人
 **公钥**：复制粘贴到 GitHub 网页后台（Settings → SSH and GPG keys）
每次你 push 代码时，GitHub 校验：你本地的私钥，能不能对上它存的公钥 → 对上就放行，不用每次输密码
>>一台电脑只需要配置一次ssh密钥，之后换仓库，换GitHub账号，都不需要重新配置，因为ssh密钥是锁定本地电脑的



 
  [![pnUfWVK.png](https://s41.ax1x.com/2026/10/11/pnUfWVK.png)](https://imgchr.com/i/pnUfWVK)
[![pnUf2b6.png](https://s41.ax1x.com/2026/10/11/pnUf2b6.png)](https://imgchr.com/i/pnUf2b6)